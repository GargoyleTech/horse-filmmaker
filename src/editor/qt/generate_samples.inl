    // Generate Samples is a one-shot operation. All inputs are sampled
    // before the first destination log is published. parts holds each
    // selected transform's ComponentRole bits (0x7e for a whole transform).
    QString generateSamples(QHash<QString,int> parts,QString target,int mode){
        if(movie || take || openRequested || s.shotId==-1)return tr("Open a shot before generating samples.");
        pause();
        if(Floating::active())return tr("Finish the active motion edit before generating samples.");
        const auto shot=speechShot();
        if(!shot || s.frame<shot->begin || s.frame>=shot->end)return tr("Place the playhead in the active shot.");
        int bounds[6]={s.frame,s.frame,s.frame,s.frame,shot->begin,shot->end-1};
        // Retail Move also follows the active time selection. Outside the
        // Motion Editor it keys the playhead only.
        const bool ranged=timeline->motionSelection(bounds);
        if(!ranged){
            if(mode!=1)return tr("Select a time range in the Motion Editor first.");
            for(int i=0;i<4;++i)bounds[i]=s.frame;
            bounds[4]=shot->begin;bounds[5]=shot->end-1;
        }
        CameraPose view={};float distance=0;
        const CameraPose *work=nullptr;
        if(mode==3){
            view=viewport->currentPose();
            distance=view.focus;
            if(!viewport->lightId.isEmpty()){
                target.clear();distance=72;
                const auto light=lights.constFind(viewport->lightId);
                if(light!=lights.cend())for(const auto &t:transforms)
                    if(t.model==light->handle && t.shot==s.shotId){target=t.id;break;}
            }else if(viewport->useWork && hasWork){
                target.clear();work=&view;
            }else target=shotCamera.value(s.shotId);
            if(!qIsFinite(distance) || distance<0)return tr("The view has an invalid focus distance.");
        }
        // Retail writes position only when pos is fully selected and
        // rotation only when rot is; Move never writes rotation.
        parts.remove(target);
        auto wanted=[mode](int bits,int part){
            return part?mode!=1 && (bits&0x70)==0x70:(bits&0x0e)==0x0e;
        };
        QSet<QString> ids;
        for(auto it=parts.cbegin();it!=parts.cend();++it)
            if(wanted(it.value(),0) || wanted(it.value(),1))ids.insert(it.key());
        if(ids.isEmpty())return tr("Select one or more destination transforms.");
        auto ref=transforms.constFind(target);
        if(!work && (ref==transforms.cend() || !ref->ref.dag || ref->shot!=s.shotId))
            return tr("The reference transform is unavailable in this shot.");
        const int first=bounds[0],last=bounds[3];
        if(last<first || (qint64(last)-first+1)*ids.size()>1250000)
            return tr("Choose a shorter time selection or fewer transforms.");
        QVector<void*> dags;
        QVector<MotionEdit::Channel> channels;
        MotionEdit::Snapshot before,after;
        QStringList ordered=ids.values();ordered.sort();
        QSet<QString> layers;
        QVector<bool> writes;
        for(const auto &id:ordered){
            auto t=transforms.constFind(id);
            if(t==transforms.cend() || t->shot!=s.shotId || !t->ref.dag)
                return tr("A selected transform is missing from this shot.");
            dags<<t->ref.dag;
            const int bits=parts.value(id);
            const bool position=wanted(bits,0),rotation=wanted(bits,1);
            for(int part=0;part<2;++part){
                // Move writes position only, as CDmeDag::MoveToTarget does.
                if(!(part?rotation:position)){channels<<MotionEdit::Channel();writes<<false;continue;}
                const auto m=t->part(part);
                MotionEdit::Channel c;
                if(!m || !m->animated || layers.contains(m->id) || !c.bind(m->id,bounds,false))
                    return (!rotation?tr("%1 needs an editable position channel over this range. For a static transform, use Create Animation Channels first."):
                        !position?tr("%1 needs an editable rotation channel over this range. For a static transform, use Create Animation Channels first."):
                        tr("%1 needs editable position and rotation channels over this range. For a static transform, use Create Animation Channels first.")).arg(t->graphName());
                layers.insert(m->id);c.capture(before);channels<<c;writes<<true;
            }
        }
        QVector<Samples> poses(channels.size());
        auto receive=[](void *ctx,int dest,int part,int frame,const PoseKey &value){
            auto &out=(*static_cast<QVector<Samples>*>(ctx))[dest*2+part];
            PoseKey key=value;key.tick=frame;out<<key;
        };
        auto host=cameraGroups.value(s.uid(s.shotId)).host;
        if(const char *reason=QtGenerateSamples(s.film,host.shot,s.fps,s.frame,first,last,
            work?nullptr:ref->ref.dag,dags.data(),dags.size(),mode,distance,work,&poses,receive))
            return tr("Cannot generate samples. %1").arg(QString::fromUtf8(reason));
        bool changed=false;
        for(int j=0;j<channels.size();++j){
            if(!writes.at(j))continue;
            auto &c=channels[j];
            const auto &values=poses.at(j);
            if(values.size()!=last-first+1)return tr("Incomplete transform sampling.");
            Samples next;
            for(auto k:c.keys)if(k.tick<c.edge[0])next<<k;
            // Guard the surrounding animation at the neighboring frames
            // when baking a finite range. A playhead-only Move inserts one key.
            if(ranged && first>bounds[4]){
                int tick=c.tick(first-1);
                if(tick<c.edge[0] && (next.isEmpty() || next.last().tick<tick))next<<c.at(tick);
            }
            for(const auto &value:values){
                int tick=c.tick(value.tick);
                auto k=Procedural::blend(c.at(tick),value,c.width,ranged?c.weight(tick):1.f);
                k.tick=tick;
                if(!next.isEmpty() && next.last().tick>=tick)return tr("This channel cannot represent every selected frame.");
                next<<k;
            }
            auto tail=std::upper_bound(c.keys.cbegin(),c.keys.cend(),c.edge[3],[](int t,const PoseKey &k){return t<k.tick;});
            if(ranged && last<bounds[5]){
                int tick=c.tick(last+1);
                if(tick>c.edge[3] && (tail==c.keys.cend() || tail->tick>tick))next<<c.at(tick);
            }
            while(tail!=c.keys.cend())next<<*tail++;
            if(!c.replace(before,after,next,changed))return tr("A generated transform sample is invalid.");
        }
        if(!changed)return tr("The selected transforms already match.");
        // Retail undo names: CDmeDag::BindTransformToDmeDag and MoveToTarget.
        history.push(new MotionEdit::Command(before,after,mode==1?tr("Move dag to target"):tr("Attach Transform")));
        timeline->update();selectControl();refreshHandles();
        return {};
    }
