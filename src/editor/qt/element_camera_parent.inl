    // CQSFMPropertyEditorDelegate::OnMoveCurrentCameraHere (0x10142060).
    // OnAttachToDmeDag(true) uses one change of basis measured at the
    // playhead. Afterwards the camera follows its new parent's animation.
    QString moveSceneCameraUnder(const QByteArray &targetId){
        using namespace SessionFile;
        using Local=StaticBake::Local;
        pause();
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film)
            return tr("Wait for the current frame to finish loading.");
        int privateCount=0;
        QByteArray before;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        QByteArray after;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            const int shot=Transfer::find(src,s.uid(s.shotId));
            const int dest=Transfer::find(src,clipGuid(targetId.constData()));
            if(shot<0 || dest<0)return tr("The selected scene element is no longer available.");
            const int root=src[shot].ref("scene"),cam=src[shot].ref("camera");
            if(root<0 || cam<0 || src[cam].type!="DmeCamera")
                return tr("The active shot needs a scene camera.");
            int transform=src[cam].ref("transform");
            if(transform<0 || src[transform].type!="DmeTransform" || cam==dest || cam==root)
                return tr("Select a parent other than the camera itself.");
            QSet<int> reachable;
            QList<int> pending{root};
            while(!pending.isEmpty()){
                int id=pending.takeLast();
                if(id<0 || reachable.contains(id))continue;
                reachable.insert(id);
                for(int child:src[id].refs("children"))pending<<child;
            }
            if(!reachable.contains(dest))return tr("Select a DAG in the active shot.");
            int old=-1;
            QHash<int,int> users;
            QSet<int> local;
            for(int g:src[shot].refs("trackGroups"))if(g>=0)
                for(int t:src[g].refs("tracks"))if(t>=0)
                    for(int clip:src[t].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip")
                        for(int ch:src[clip].refs("channels"))if(ch>=0)local.insert(ch);
            for(int i=0;i<int(src.nodes.size());++i){
                const auto &e=src[i];
                if(i!=shot && e.type=="DmeFilmClip" && (e.ref("camera")==cam || e.ref("scene")==root))
                    return tr("Another shot shares this scene or camera.");
                for(int child:e.refs("children"))if(child==cam){
                    if(old>=0 || !reachable.contains(i))return tr("The camera has multiple parents or belongs to another scene.");
                    old=i;
                }
                for(const auto &a:e.attrs)if(a.name=="transform" || a.name=="log" || a.name=="layers")
                    for(int r:a.refs)if(r>=0)++users[r];
            }
            if(old==dest)return tr("The camera already has this parent.");
            if(users.value(transform)!=1 || src[cam].ref("overrideParent")>=0)
                return tr("The camera transform is shared or locked.");
            auto dag=[&](int id){return QtScriptDagById(s.film,src[id].guid.data());};
            void *camera=dag(cam),*parent=dag(dest);
            if(!camera || !parent || QtLockWouldCycle(camera,parent) || QtScriptHasConstraint(camera))
                return tr("Cannot move a constrained camera or create a hierarchy cycle.");
            auto read=[](const float *v){
                Local result{{v[0],v[1],v[2]},QQuaternion(v[6],v[3],v[4],v[5])};
                if(!qIsFinite(result.p.lengthSquared()) || !qIsFinite(result.q.lengthSquared()) ||
                   qAbs(result.q.lengthSquared()-1.f)>.02f)throw std::runtime_error("Invalid camera pose.");
                result.q.normalize();return result;
            };
            auto world=[&](int id){
                if(id<0)return Local{};
                float p[7];auto ptr=dag(id);
                if(!ptr || !QtDagPose(ptr,p))
                    throw std::runtime_error("Cannot evaluate camera space. Check for locks, scale or shared parents.");
                return read(p);
            };
            Local base=world(dest);
            QQuaternion inverse=base.q.conjugated();
            Local fromWorld{inverse.rotatedVector(-base.p),inverse};
            Local pose=fromWorld.compose(world(cam));
            Local delta=fromWorld.compose(world(old));
            auto encode=[](const Local &v,bool rotation){
                if(!qIsFinite(v.p.lengthSquared()) || !qIsFinite(v.q.lengthSquared()))
                    throw std::runtime_error("Invalid converted camera transform.");
                return rotation?real(v.q.x())+real(v.q.y())+real(v.q.z())+real(v.q.scalar()):
                                real(v.p.x())+real(v.p.y())+real(v.p.z());
            };
            DmxWriter out;out.import(src,before);
            auto children=[&](int id,bool append){
                auto a=src[id].find("children");
                if(a && (a->kind!=15 || !a->strings.empty()))
                    throw std::runtime_error("Cannot change external DAG child references.");
                QByteArray refs;int count=0;
                for(int child:src[id].refs("children"))if(child!=cam){refs+=word(child);++count;}
                if(append){refs+=word(cam);++count;}
                out.replaceField(src,id,"children",15,word(count)+refs);
            };
            if(old>=0)children(old,false);
            children(dest,true);
            out.replaceField(src,transform,"position",10,encode(pose,false));
            out.replaceField(src,transform,"orientation",13,encode(pose,true));

            // CDmeDag::OnAttachToDmeDag edits only the topmost log layer.
            // Preserve key times, curve types, lower layers and defaults.
            bool seen[2]={};
            for(int i=0;i<int(src.nodes.size());++i){
                const auto &e=src[i];
                if(e.type!="DmeChannel" || e.ref("toElement")!=transform)continue;
                auto raw=e.str("toAttribute");
                auto field=QByteArray(raw.data(),int(raw.size())).toLower();
                if(field!="position" && field!="orientation")continue;
                bool rot=field=="orientation";
                int log=e.ref("log");
                if(!local.contains(i) || src.num(i,"mode")!=3 || seen[rot] || log<0 ||
                   users.value(log)!=1 || src[log].type!=(rot?"DmeQuaternionLog":"DmeVector3Log"))
                    return tr("Unsupported or shared camera animation channel.");
                seen[rot]=true;
                const auto &layers=src[log].refs("layers");
                if(layers.empty())continue;
                int id=layers.back();
                if(id<0 || users.value(id)!=1 || src[id].type!=(rot?"DmeQuaternionLogLayer":"DmeVector3LogLayer"))
                    return tr("Unsupported or shared camera animation layer.");
                const auto &node=src[id];
                auto times=node.find("times"),values=node.find("values"),packed=node.find("compressed");
                if(!times || !times->count)continue;
                int type=rot?13:10,width=rot?16:12;
                if(times->kind!=21 || times->count>INT_MAX/width)return tr("Invalid camera key times.");
                int n=int(times->count);
                QByteArray data;
                if(packed && !src.binary(*packed).empty()){
                    HandleTrim::Samples samples;
                    if(!QtReadBakeLayer(node.guid.data(),&samples,HandleTrim::Samples::send) ||
                       samples.count!=n || samples.width!=width || samples.times!=before.mid(times->data,n*4))
                        return tr("Cannot unpack the camera animation.");
                    data=samples.values;
                    out.replaceField(src,id,"compressed",6,word(0));
                }else{
                    if(!values || values->kind!=type+14 || values->count!=times->count)
                        return tr("Invalid camera keys.");
                    data=before.mid(values->data,n*width);
                }
                if(data.size()!=n*width)return tr("Incomplete camera keys.");
                QByteArray result=word(n);
                result.reserve(4+data.size());
                for(int j=0;j<n;++j){
                    float v[]={0.f,0.f,0.f,0.f,0.f,0.f,1.f};
                    memcpy(v+(rot?3:0),data.constData()+j*width,width);
                    result+=encode(delta.compose(read(v)),rot);
                }
                out.replaceField(src,id,"values",type+14,result);
            }
            after=out.encode();
        }catch(const std::exception &e){return utf(e.what());}
        ClipHistory::Change step;step.label=tr("Move Camera Under Dag");
        restoreLayerSelection(step,{});
        return finishStructure(step,before,after,s.frame);
    }
    void addCameraParentCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!s.film || !item || (item->isSelected() && elements->selectedItems().size()>1))return;
        auto id=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
        if(id.size()!=16 || !QtScriptDagById(s.film,id.constData()))return;
        auto action=new QAction(tr("Move current camera under this dag"),&menu);
        connect(action,&QAction::triggered,this,[this,id]{
            auto error=moveSceneCameraUnder(id);
            if(!error.isEmpty())QMessageBox::warning(this,tr("Move Camera Under Dag"),error);
        });
        // Retail 0x145c40 lists this directly before Bake static transforms.
        QAction *bake=nullptr;
        for(auto present:menu.actions())if(present->text()==tr("Bake static transforms")){bake=present;break;}
        if(bake)menu.insertAction(bake,action);
        else menu.addAction(action);
        auto current=cameraGroups.value(s.uid(s.shotId)).selected;
        action->setEnabled(!current.isEmpty() && current!=clipGuid(id.constData()));
    }
