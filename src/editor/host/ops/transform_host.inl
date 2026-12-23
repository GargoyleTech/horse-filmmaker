#include "movieobjects/dmetransform.h"
#include "movieobjects/dmetransformcontrol.h"
#include "movieobjects/dmedag.h"
#include "movieobjects/dmecontrolgroup.h"

// Snapshot the evaluated origin of a picker candidate, including cameras
// outside the current view. The modal dialog never holds a native DAG.
bool QtDagOrigin(void *ptr,float *out){
    auto dag=static_cast<CDmeDag*>(ptr);
    if(!dag || !dag->GetTransform())return false;
    matrix3x4_t transform;
    dag->GetAbsTransform(transform);
    for(int i=0;i<3;++i)out[i]=transform[i][3];
    return true;
}

static void SampleTransform(void *ptr,ModelPose &out){
    auto t=static_cast<CDmeTransform*>(ptr);
    auto p=t->GetPosition();QAngle a;QuaternionAngles(t->GetOrientation(),a);
    out={p.x,p.y,p.z,a.x,a.y,a.z,0,0};
}
static bool CameraLocal(void *ptr,const CameraPose &world,ModelPose &out){
    auto dag=static_cast<CDmeDag*>(ptr);
    if(!dag)return false;
    matrix3x4_t parent,inv,goal,result;
    AngleMatrix(QAngle(world.pitch,world.yaw,world.roll),Vector(world.x,world.y,world.z),goal);
    dag->GetParentWorldMatrix(parent);MatrixInvert(parent,inv);ConcatTransforms(inv,goal,result);
    Vector pos;QAngle a;MatrixAngles(result,a,pos);
    dag->GetTranslationParentWorldMatrix(parent);
    VectorITransform(Vector(world.x,world.y,world.z),parent,pos);
    out={pos.x,pos.y,pos.z,a.x,a.y,a.z,0,0};return true;
}
static void WriteStatic(void *ptr,bool rotation,const PoseKey &key){
    CDisableUndoScopeGuard scope;
    auto t=static_cast<CDmeTransform*>(ptr);const auto v=key.v;
    if(rotation)t->SetOrientation(Quaternion(v[0],v[1],v[2],v[3]));
    else t->SetPosition(Vector(v[0],v[1],v[2]));
}
static bool ActiveTransformClip(const QtLog&,int);
template<class T> static void WriteTransformKeys(const QtLog&,int,const int*,const float*);
#include "new_channel_host.inl"
#include "lock_host.inl"
#include "anchor_host.inl"
#include "eye_host.inl"
#include "scale_host.inl"
#include "light_host.inl"
#include "camera_host.inl"
static std::map<CDmeFilmClip*,std::vector<CDmeDag*>> rigHandles;
#include "biped_host.inl"
static void ReadTransforms(CDmeFilmClip *shot){
    auto &handles=rigHandles[shot];handles.clear();
    std::map<CDmElement*,int> owners,dagOwners;
    std::map<CDmElement*,CDmeTransformControl*> pivotControls;
    std::map<CDmeTransformControl*,CDmeTransform*> helperTargets;
    std::set<CDmeTransform*> skeleton;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
        auto model=set->GetValueElement<CDmeGameModel>("gameModel");
        auto root=set->GetValueElement<CDmeDag>("dag");
        if(model){
            for(unsigned k=0;k<model->NumBones();++k)skeleton.insert(model->GetBone(k));
            if(auto view=model->GetValueElement<CDmeDag>("viewTargetDag"))skeleton.insert(view->GetTransform());
        }else if(root){
            if(auto t=root->GetTransform())dagOwners[t]=int(root->GetHandle());
        }else continue;
        auto &controls=set->GetControls();
        // GetControlDrawInfo 0x2e37b0. Resolve names within this set even
        // when several characters in the same shot use the same rig.
        struct DisplayLink {const char *pole,*joint;};
        static constexpr DisplayLink links[]={
            {"rig_knee_R","bip_knee_R"},{"rig_knee_L","bip_knee_L"},
            {"rig_elbow_R","bip_lowerArm_R"},{"rig_elbow_L","bip_lowerArm_L"}
        };
        for(const auto &link:links){
            CDmeTransformControl *pole=nullptr,*joint=nullptr;
            for(int j=0;j<controls.Count();++j)if(auto c=controls[j]){
                if(!stricmp(c->GetName(),link.pole))pole=CastElement<CDmeTransformControl>(c);
                else if(!stricmp(c->GetName(),link.joint))joint=CastElement<CDmeTransformControl>(c);
            }
            if(!pole)continue;
            auto target=joint?joint->GetTransform():nullptr;
            // Generated sets can call the control "bone 8 (bip_knee_R)".
            // Resolve against this model's actual transform, even if hidden.
            if(!target && model)for(unsigned k=0;k<model->NumBones();++k){
                auto bone=model->GetBone(k);if(!bone)continue;
                char label[96];sprintf_s(label,"bone %u (%s)",k,link.joint);
                if(!stricmp(bone->GetName(),link.joint) || !stricmp(bone->GetName(),label)){
                    target=bone;break;
                }
            }
            if(target)helperTargets[pole]=target;
        }
        for(int j=0;j<controls.Count();++j)if(auto control=controls[j])
            for(auto attr:{"positionChannel","orientationChannel"})
                if(auto ch=control->GetValueElement<CDmeChannel>(attr))
                    if(auto t=ch->GetToElement()){
                        if(auto binding=CastElement<CDmeConstraintSlave>(t))t=binding->GetTransform();
                        if(!t)continue;
                        if(auto tc=CastElement<CDmeTransformControl>(control)){
                            auto inserted=pivotControls.emplace(t,tc);
                            if(!inserted.second && inserted.first->second!=tc)inserted.first->second=nullptr;
                        }
                        if(model)owners[t]=int(model->GetHandle());
                        else dagOwners.emplace(t,int(root->GetHandle()));
                    }
    }
    auto add=[&](CDmeDag *dag,CDmeTransform *t,int model,int bone){
        if(!t)return;
        auto p=t->GetPosition();auto q=t->GetOrientation();
        TransformRef ref={t,dag,SampleTransform,CameraLocal,WriteStatic};
        if(dag && dag->GetTransform()==t)
            if(auto parent=dag->GetParent())ref.displayParent=parent->GetTransform();
        auto foundPivot=pivotControls.find(t);
        auto control=foundPivot!=pivotControls.end()?foundPivot->second:
            dag && dag->GetTransform()==t?dag->FindTransformControl():nullptr;
        if(control){
            // Indexed names generated by ExistingSet are not anatomical
            // labels. Keep the studio name for side colors and bone links.
            if(bone<0 || strnicmp(control->GetName(),"bone ",5))
                V_strncpy(ref.displayName,control->GetName(),sizeof ref.displayName);
            auto helper=helperTargets.find(control);
            if(helper!=helperTargets.end())ref.displayTarget=helper->second;
            if(stricmp(control->GetName(),"rootTransform"))
                if(auto group=FindReferringElement<CDmeControlGroup>(control,"controls",true,TD_ALL))
                    for(auto name:{"Body","Arms","Legs","RightFingers","LeftFingers"})
                        if(!stricmp(group->GetName(),name)){ref.skeletonShape=true;break;}
            auto &offset=control->GetPivotOffset();
            if(offset.IsValid())memcpy(ref.pivot,offset.Base(),sizeof ref.pivot);
            ref.pivotHandle=int(control->GetHandle());
            ref.setPivot=[](int handle,const float *xyz){
                auto tc=GetElement<CDmeTransformControl>(DmElementHandle_t(handle));
                Vector v(xyz[0],xyz[1],xyz[2]);
                if(!tc || !v.IsValid())return false;
                tc->SetPivotOffset(v);
                return true;
            };
        }
        auto name=(bone==-3 || bone==QtDagBone)?dag->GetName():t->GetName();
        if(bone==QtDagBone && model==int(dag->GetHandle()))bone=-1;
        QtTransform(&t->GetId(),int(shot->GetHandle()),model,name,bone,ref,
                    {0,{p.x,p.y,p.z,0}},{0,{q.x,q.y,q.z,q.w}});
    };
    int handle=int(shot->GetHandle());
    QtCameraGroup(handle,{shot,SelectShotCamera,ShotLocalCamera,InsertShotCamera,RemoveShotCamera,SyncShotRoot,SampleShotOptics});
    // Scene locks point to the actual scene DAG, which has no control row.
    if(auto root=shot->GetScene(false))add(root,root->GetTransform(),-1,QtSceneRoot);
    std::set<CDmeCamera*> found;
    auto camera=[&](CDmeCamera *cam){
        if(!cam || !cam->GetTransform() || !found.insert(cam).second)return;
        auto t=cam->GetTransform();
        add(cam,t,-1,-1);
        QtSceneCamera(handle,int(cam->GetHandle()),cam->GetName(),&cam->GetId(),&t->GetId(),cam==shot->GetCamera());
    };
    camera(shot->GetCamera());
    std::set<CDmeDag*> seen;
    std::vector<CDmeDag*> pending{shot->GetScene(false)};
    while(!pending.empty()){
        auto dag=pending.back();pending.pop_back();
        if(!dag || !seen.insert(dag).second)continue;
        if(auto cam=CastElement<CDmeCamera>(dag))camera(cam);
        // Attachment controls are ordinary DAGs parented under model bones.
        auto transform=dag->GetTransform();
        bool attachment=!stricmp(dag->GetTypeString(),"DmeDag") && owners.count(transform) && !skeleton.count(transform);
        // A light kit can expose both lightRoot and a separate child handle.
        // Only register actual controls, never the light or camera descendants.
        bool handleDag=!stricmp(dag->GetTypeString(),"DmeRigHandle");
        auto generic=dagOwners.find(transform);
        if(transform && generic!=dagOwners.end() && (handleDag || !stricmp(dag->GetTypeString(),"DmeDag"))){
            add(dag,transform,generic->second,QtDagBone);
            handles.push_back(dag);
        }else if(transform && (attachment || handleDag)){
            auto t=dag->GetTransform();
            add(dag,t,owners.count(t)?owners[t]:-3,-3);
            handles.push_back(dag);
        }
        if(!stricmp(dag->GetTypeString(),"DmeGameParticleSystem")){
            int id=int(dag->GetHandle());
            if(auto t=dag->GetTransform()){
                add(dag,t,id,-1);QtParticleTransform(&dag->GetId(),-1,&t->GetId());
            }
            CDmrElementArrayConst<CDmeTransform> points(dag,"controlPoints");
            for(int j=0;j<points.Count();++j)if(auto t=points[j]){
                CDmeDag *child=nullptr;
                for(int k=0;k<dag->GetChildCount();++k){
                    auto d=dag->GetChild(k);
                    if(d && d->GetTransform()==t){child=d;break;}
                }
                add(child,t,id,-1);QtParticleTransform(&dag->GetId(),j,&t->GetId());
            }
        }
        if(auto l=CastElement<CDmeProjectedLight>(dag)){
            if(l->GetTransform()){
                ReadLightProperties(shot,l);
                add(l,l->GetTransform(),int(l->GetHandle()),-1);
            }
        }
        if(auto m=CastElement<CDmeGameModel>(dag)){
            int id=int(m->GetHandle());
            QtOriginalModel(id,m->GetModelName(),&m->GetId(),&shot->GetId(),m->GetName(),CanInstallEyes(m));
            if(auto view=m->GetValueElement<CDmeDag>("viewTargetDag"))
                add(view,view->GetTransform(),id,-2);
            add(m,m->GetTransform(),id,-1);
            for(unsigned k=0;k<m->NumBones();++k)if(auto b=m->GetBone(k))add(b->GetDag(),b,id,int(k));
        }
        for(int i=0;i<dag->GetChildCount();++i)pending.push_back(dag->GetChild(i));
    }
    SfmMovieDrivenTransforms(shot,[](const void *id,bool rotation){
        QtTransformLayer(id,rotation,{},nullptr,nullptr,-1,nullptr);
        QtDrivenField(id,rotation?"orientation":"position");
    });
}
static bool ActiveTransformClip(const QtLog &b,int frame){
    auto film=static_cast<CDmeFilmClip*>(b.film);
    auto shot=static_cast<CDmeFilmClip*>(b.shot);
    auto c=static_cast<CDmeChannelsClip*>(b.clip);
    auto t=film->ToChildMediaTime(film->GetStartTime()+DmeTime_t(int(std::llround(frame*10000./b.fps))));
    if(b.movieLevel && (t<shot->GetStartTime() || t>=shot->GetEndTime()))return false;
    auto local=b.movieLevel?t:shot->ToChildMediaTime(t);
    return local>=c->GetStartTime() && local<c->GetEndTime();
}
template<class T> static void WriteTransformKeys(const QtLog &b,int n,const int *ticks,const float *values){
    CDisableUndoScopeGuard scope;
    CUtlVector<DmeTime_t> times;CUtlVector<T> data;
    for(int i=0;i<n;++i){
        T value;memcpy(&value,values+4*i,sizeof(T));
        times.AddToTail(DmeTime_t(ticks[i]));data.AddToTail(value);
    }
    static_cast<CDmeTypedLogLayer<T>*>(b.layer)->SetAllKeys(times,data);
}
// dmelog.cpp compressed_stream_t stores three independently run-length
// encoded components. GetKeyValue assumes complete streams and can read
// beyond the block if a run is truncated. Validate before enumerating it.
static bool CheckTransformStream(const CUtlBinaryBlock &data,int count){
    const auto *bytes=static_cast<const unsigned char*>(data.Get());
    const int size=data.Length();
    if(!bytes || size<32 || count<=0)return false;
    float header[6];memcpy(header,bytes,sizeof header);
    for(float v:header)if(!IsFinite(v))return false;
    int offsets[]={32,0,0,size};memcpy(offsets+1,bytes+24,8);
    if(offsets[1]<=32 || offsets[1]>=offsets[2] || offsets[2]>=size)return false;
    for(int axis=0;axis<3;++axis){
        int pos=offsets[axis],end=offsets[axis+1],remaining=count;
        while(pos<end){
            if(end-pos<2)return false;
            int used=bytes[pos],total=bytes[pos+1];pos+=2;
            if(!used || used>total || total>remaining || end-pos<2*used)return false;
            pos+=2*used;remaining-=total;
        }
        if(remaining)return false;
    }
    return true;
}
template<class T> static bool TransformEncoding(CDmeTypedLogLayer<T> *layer,const CUtlBinaryBlock *&packed);
#include "layer_host.inl"

// Curve_Interpolate for positions and orientations has no scalar-style
// min/max clamp. Decay (14) writes just Y for vectors and a zero quaternion
// for rotations. QtValidTransformWord excludes it on both sides of a key.
template<class T> static bool TransformEncoding(CDmeTypedLogLayer<T> *layer,const CUtlBinaryBlock *&packed){
    packed=nullptr;
    if(!layer)return false;
    const int n=layer->GetKeyCount();
    CDmrArrayConst<T> data(layer,"values");
    CDmrArrayConst<int> curves(layer,"curvetypes");
    if(layer->IsUsingCurveTypes()){
        auto log=CastElement<CDmeTypedLog<T>>(layer->GetOwnerLog());
        if(!log || (!n && !QtLayerHost::FiniteOverlay(layer)) || curves.Count()!=n ||
           !CastElement<CDmeTypedCurveInfo<T>>(log->GetCurveInfo()) ||
           !QtValidTransformWord(log->GetDefaultCurveType()))return false;
        auto right=log->GetRightEdgeTime();
        if(right==DMETIME_INVALID)return false;
        for(int side=0;side<2;++side){
            if(!QtValidTransformWord(log->GetEdgeCurveType(side)))return false;
            // With edge info disabled GetZeroValue<Quaternion> is (0,0,0,0).
            // The virtual neighbors don't affect interior slerps. A custom
            // right edge, however, can interpolate directly to that value.
            if(log->IsUsingEdgeInfo() || (side && right!=DMETIME_ZERO)){
                T value;
                log->GetZeroValue(side,value);
                if(!QtLayerHost::ValidSample(value))return false;
            }
        }
        for(int i=0;i<n;++i)if(!QtValidTransformWord(curves[i]))return false;
    }else if(curves.Count()!=0)return false;
    if(!layer->IsCompressed())return data.Count()==n;
    if(data.Count()!=0 || !layer->HasAttribute("compressed",AT_VOID))return false;
    packed=&layer->GetAttribute("compressed")->GetValue<CUtlBinaryBlock>();
    return CheckTransformStream(*packed,n);
}

template<class T> static bool SampleTransformCurve(const QtLog &b,int tick,float *out){
    auto layer=static_cast<CDmeTypedLogLayer<T>*>(b.layer);
    if(!out || !layer || !layer->GetKeyCount() || tick==DMETIME_INVALID.GetTenthsOfMS())return false;
    // Copy immediately: native interpolation returns a shared scratch value.
    // Before the first key the implicit quaternion edge may be non-unit.
    T sample=layer->GetValue(DmeTime_t(tick));
    if(!QtLayerHost::ValidSample(sample))return false;
    memcpy(out,&sample,sizeof(T));
    return true;
}

template<class T> static bool BindTransformCurve(CDmeTypedLog<T> *log,QtLog &b){
    if(!log || !log->IsUsingCurveTypes() || log->GetNumLayers()<1)return false;
    QtLog binding=b;
    auto layer=EditableLayer(log,binding);
    if(!layer)return false;
    if(binding.layerCount==1){
        // Stacks have already gone through the same checks in EditableLayer.
        auto raw=static_cast<CDmeLog*>(log)->GetLayer(0);
        auto layers=log->GetAttribute("layers");
        const CUtlBinaryBlock *packed=nullptr;
        if(!layers || !CastElement<CDmeTypedLogLayer<T>>(raw) || layer->GetOwnerLog()!=log ||
           !QtLayerHost::UniqueReference(log,"log",nullptr) ||
           !QtLayerHost::UniqueReference(layer,"layers",layers) ||
           !TransformEncoding(layer,packed))return false;
        DmeTime_t previous=DMETIME_INVALID;
        for(int i=0;i<layer->GetKeyCount();++i){
            auto time=layer->GetKeyTime(i);
            if(time<=previous || !QtLayerHost::ValidSample(layer->GetKeyValue(i)))return false;
            previous=time;
        }
    }
    binding.layer=layer;
    binding.defaultCurve=log->GetDefaultCurveType();
    binding.curveRightTick=log->GetRightEdgeTime().GetTenthsOfMS();
    binding.curveEdges=log->IsUsingEdgeInfo() || binding.curveRightTick!=0 ||
                       log->GetEdgeCurveType(0)!=binding.defaultCurve || log->GetEdgeCurveType(1)!=binding.defaultCurve;
    T left;
    log->GetZeroValue(0,left);
    binding.validLeftEdge=QtLayerHost::ValidSample(left);
    binding.sampleTransform=SampleTransformCurve<T>;
    b=binding;
    return true;
}
template<class T> static void ReadTransformKeys(CDmeChannel *ch,QtLog b,bool rotation){
    auto log=ch->GetValueElement<CDmeTypedLog<T>>("log");
    CDmeTypedLogLayer<T> *layer=nullptr;
    if(log && log->IsUsingCurveTypes()){
        if(BindTransformCurve(log,b))layer=static_cast<CDmeTypedLogLayer<T>*>(b.layer);
    }else layer=EditableLayer(log,b);
    const auto &id=ch->GetToElement()->GetId();
    const CUtlBinaryBlock *packed=nullptr;
    if(ch->GetMode()!=CM_PLAY || !TransformEncoding(layer,packed)){
        QtTransformLayer(&id,rotation,b,nullptr,nullptr,-1,ActiveTransformClip);return;
    }
    b.layer=layer;b.write=WriteTransformKeys<T>;
    int n=layer->GetKeyCount();std::vector<PoseKey> keys(n);
    for(int i=0;i<n;++i){
        keys[i].tick=layer->GetKeyTime(i).GetTenthsOfMS();
        if(log->IsUsingCurveTypes())keys[i].curve=layer->GetKeyCurveType(i);
        auto value=layer->GetKeyValue(i);
        memcpy(keys[i].v,&value,sizeof(T));
    }
    QtTransformLayer(&id,rotation,b,&layer->GetId(),keys.data(),n,ActiveTransformClip,
                     packed?packed->Get():nullptr,packed?packed->Length():0,log->IsUsingCurveTypes());
    ReadGraphBookmarks(log,layer);
}

// SetAllKeys explicitly refuses a layer with curveInfo. Append in time
// order and disable redundant-key removal so one-tick cuts survive.
template<class T> static void WriteCurved(const QtLog &b,int n,const PoseKey *keys){
    auto layer=static_cast<CDmeTypedLogLayer<T>*>(b.layer);
    if(!layer || n<0 || (n && !keys) || !layer->IsUsingCurveTypes())return;
    if(!n && (!QtLayerHost::Owner<T>(b) || !QtLayerHost::FiniteOverlay(layer)))return;
    // Validate the entire edit before clearing the only authored take.
    for(int i=0;i<n;++i){
        T value;memcpy(&value,keys[i].v,sizeof value);
        if(keys[i].tick==DMETIME_INVALID.GetTenthsOfMS() || (i && keys[i].tick<=keys[i-1].tick) ||
           !QtValidTransformWord(keys[i].curve) || !QtLayerHost::ValidSample(value))return;
    }
    layer->ClearKeys();
    for(int i=0;i<n;++i){
        T value;memcpy(&value,keys[i].v,sizeof value);
        layer->SetKey(DmeTime_t(keys[i].tick),value,keys[i].curve,false);
    }
}
void QtWriteCurveKeys(const QtLog &b,bool rotation,int n,const PoseKey *keys){
    CDisableUndoScopeGuard scope;
    if(rotation)WriteCurved<Quaternion>(b,n,keys);
    else WriteCurved<Vector>(b,n,keys);
}

// A retail animation set can omit every channel for live helper bones.
// Attach just those missing pairs, preserving the original transform IDs.
bool QtProcedureTracks(LiveChannels &channels,int n,const TransformRef *refs,LiveTransform *parts){
    CDisableUndoScopeGuard scope;
    auto shot=static_cast<CDmeFilmClip*>(channels.clock.shot);
    if(!shot)return false;
    if(!n){DropChannels(shot,channels.group);return true;}
    auto set=CreateElement<CDmeAnimationSet>("Procedural Bones",shot->GetFileId());
    if(!set)return false;
    NewChannels animation(shot,set,channels);
    for(int i=0;i<n;++i){
        auto t=static_cast<CDmeTransform*>(refs[i].transform);
        if(!t || !animation.transform(static_cast<CDmeDag*>(refs[i].dag),t,t->GetName(),parts[i]))return false;
    }
    return animation.attach();
}
