    void *anchorDag(QString id)const{
        auto t=transforms.constFind(id);
        if(t==transforms.constEnd() || t->shot!=s.shotId || currentLink(id).flags || Biped::known(s.uid(t->model)))return nullptr;
        return t->ref.dag;
    }
    bool resolveAnchors(FacePose &pose,bool inspectAll=false)const{
        for(const auto &a:pose.anchors){
            if(a.moving()){
                if(!resolveMovingAnchor(a,pose,inspectAll))return false;
                continue;
            }
            auto ids=a.world[0].keys();
            if(shown!=s.frame || ids.isEmpty() || ids!=a.world[1].keys())return false;
            QVector<void*> dags;
            QVector<float> world(7*ids.size()),local(world.size());
            float saved[7];memcpy(saved,a.saved[0].v,12);memcpy(saved+3,a.saved[1].v,16);
            for(int i=0;i<ids.size();++i){
                auto dag=anchorDag(ids[i]);if(!dag)return false;
                dags.append(dag);
                const auto &t=transforms.constFind(ids[i]).value();
                for(int r=0;r<2;++r){
                    auto m=t.part(r);if(!m || !m->animated)return false;
                    memcpy(world.data()+7*i+r*3,a.world[r].value(ids[i]).v,r?16:12);
                }
            }
            if(!QtAnchorPose(anchorDag(a.id),saved,ids.size(),dags.constData(),world.constData(),local.data()))return false;
            for(int r=0;r<2;++r){
                for(int i=0;i<ids.size();++i){
                    if(!inspectAll && !presetPart(ids[i],r))continue;
                    PoseKey value={};memcpy(value.v,local.constData()+7*i+r*3,r?16:12);
                    pose.bones[r].insert(ids[i],value);
                }
            }
        }
        pose.anchors.clear();return true;
    }
    QString captureAnchored(const FaceLibrary &lib,UserPresets::Pose &pose,bool updating=false){
        FacePose test;AnchorPose a;a.id=lib.pairId(pose.anchor);
        float ref[7];
        if(shown!=s.frame || !QtDagPose(anchorDag(a.id),ref))
            return tr("Choose an unlocked anchor without a rig or scale override.");
        pose.anchorPosition=QByteArray(reinterpret_cast<const char*>(ref),12);
        pose.anchorOrientation=QByteArray(reinterpret_cast<const char*>(ref+3),16);
        memcpy(a.saved[0].v,ref,12);memcpy(a.saved[1].v,ref+3,16);
        QStringList names;
        if(updating)names=pose.bones[0].keys();
        else for(auto id:presetBones){
            auto name=lib.boneNames[0].value(id);
            if(!name.isEmpty() && lib.pairId(name)==id)names<<name;
        }
        if(names.isEmpty())return tr("Select at least one transform with both position and rotation.");
        for(auto name:names){
            auto id=lib.pairId(name);float world[7];
            if(id==a.id)memcpy(world,ref,sizeof world);
            else if(!QtDagPose(anchorDag(id),world))return tr("Cannot evaluate %1 in world space.").arg(name);
            for(int r=0;r<2;++r){
                pose.bones[r][name]=QByteArray(reinterpret_cast<const char*>(world+r*3),r?16:12);
                PoseKey v={};memcpy(v.v,world+r*3,r?16:12);a.world[r][id]=v;
            }
        }
        if(!updating)pose.separateAnchor=!pose.bones[0].contains(pose.anchor);
        test.anchors.append(a);
        if(!UserPresets::validPose(pose) || !resolveAnchors(test))return tr("Select unlocked, animated transforms on the same character as the anchor.");
        return {};
    }

    // Evaluate the same local channels used by the film, including parents
    // outside the control mask. Never scrub the live editor to collect a pose.
    struct AnchorClock {
        QHash<void*,const TransformData*> byDag;
        int tick=0;
        AnchorClock(){
            for(auto it=transforms.cbegin();it!=transforms.cend();++it)
                if(it->shot==s.shotId && it->ref.dag)byDag.insert(it->ref.dag,&it.value());
        }
        static bool sample(void *ctx,void *dag,float *local){
            auto &clock=*static_cast<AnchorClock*>(ctx);
            auto t=clock.byDag.value(dag);
            if(!t)return true;
            if(currentLink(t->id).flags)return false;
            for(int r=0;r<2;++r){
                auto m=t->part(r);
                if(!m)return false;
                if(!m->animated)continue;
                if(!m->log.clip)return false;
                int at=QtAnimationTick(m->log,clock.tick,true);
                PoseKey key={};
                if(m->log.sampleTransform || (m->log.below &&
                    (m->keys.isEmpty() || at<m->keys.first().tick || at>m->keys.last().tick))){
                    if(!m->evaluate(at,key))return false;
                }else{
                    if(m->keys.isEmpty())continue;
                    key=interpolate(m->keys,at,r);
                }
                memcpy(local+3*r,key.v,r?16:12);
            }
            return true;
        }
        static PoseKey interpolate(const Samples &keys,int tick,int r){
            auto hi=std::lower_bound(keys.cbegin(),keys.cend(),tick,[](const PoseKey &k,int t){return k.tick<t;});
            if(hi==keys.cend())return keys.last();
            if(hi==keys.cbegin() || hi->tick==tick)return *hi;
            PoseKey k=*(hi-1);
            float u=float((double(tick)-k.tick)/(double(hi->tick)-k.tick));
            if(r)TransformGraph::store(k,QQuaternion::slerp(TransformGraph::rotation(k),TransformGraph::rotation(*hi),u));
            else for(int j=0;j<3;++j)k.v[j]+=u*(hi->v[j]-k.v[j]);
            return k;
        }
        static void append(Samples &keys,int offset,const float *v,int r){
            PoseKey k={};k.tick=offset;memcpy(k.v,v,r?16:12);
            if(r && !keys.isEmpty() && QQuaternion::dotProduct(TransformGraph::rotation(k),TransformGraph::rotation(keys.last()))<0)
                for(int j=0;j<4;++j)k.v[j]=-k.v[j];
            keys.append(k);
        }
    };
    QString captureMovingAnchor(const FaceLibrary &lib,UserPresets::Pose &pose){
        int bounds[6]={};
        auto ref=anchorDag(lib.pairId(pose.anchor));
        if(!ref || shown!=s.frame || !timeline->motionSelection(bounds))
            return tr("Choose an unlocked reference and a Motion Editor time range.");
        auto names=pose.animation[1].keys();
        for(auto name:pose.animation[2].keys())if(!pose.animation[1].contains(name))names.append(name);
        if(names.isEmpty())return tr("Select a transform to capture relative to the moving anchor.");
        QVector<void*> dags;
        const Motion *source=nullptr;
        for(auto name:names){
            auto id=lib.pairId(name);auto dag=anchorDag(id);
            if(!dag)return tr("Cannot capture the transform pair for %1.").arg(name);
            auto &t=transforms.constFind(id).value();
            for(int r=0;r<2;++r){
                auto m=t.part(r);
                if(!m || !m->animated || !m->log.clip || !m->active(m->log,bounds[0]) || !m->active(m->log,bounds[3]))
                    return tr("Both transform channels must cover the selection for %1.").arg(name);
                source=m;
            }
            dags.append(dag);
        }
        int edges[4];
        if(!motionLayerEdges(source->log,bounds,edges))return tr("Cannot map the selection into the anchor clip.");
        qint64 start=QtAnimationTick(source->log,edges[0],false),end=QtAnimationTick(source->log,edges[3],false);
        if(end<=start || start-s.shotTicks<=INT_MIN || end-s.shotTicks>=INT_MAX ||
           ((end-start+99)/100+2)*2*(names.size()+1)>1000000)
            return tr("Choose a shorter time selection or fewer transforms.");
        pose.animation[1].clear();pose.animation[2].clear();
        pose.separateAnchor=!names.contains(pose.anchor);
        AnchorClock clock;
        QVector<float> out(7*(names.size()+1));
        // AddPreset 0x8ee40 specifies a 100 tick sampling interval.
        for(qint64 t=start;;t=qMin(end,t+100)){
            clock.tick=int(t);
            if(!QtAnchorFrame(ref,dags.size(),dags.constData(),&clock,AnchorClock::sample,nullptr,nullptr,out.data()))
                return tr("Cannot sample this hierarchy. Check locks, parentage and scale.");
            int offset=int(t-s.shotTicks);
            for(int r=0;r<2;++r){
                AnchorClock::append(pose.anchorSamples[r],offset,out.constData()+3*r,r);
                for(int i=0;i<names.size();++i)
                    AnchorClock::append(pose.animation[1+r][names[i]],offset,out.constData()+7*(i+1)+3*r,r);
            }
            if(t==end)break;
        }
        return UserPresets::validPose(pose)?QString():tr("The sampled anchor or transform data is invalid.");
    }
    bool resolveMovingAnchor(const AnchorPose &a,FacePose &pose,bool inspectAll)const{
        auto ref=anchorDag(a.id);
        auto ids=a.motion[0].keys();
        if(!ref || ids.isEmpty() || ids!=a.motion[1].keys() || shown!=s.frame)return false;
        QVector<void*> dags;
        QSet<int> offsets;
        auto include=[&](const Samples &keys){
            for(auto &k:keys)offsets.insert(k.tick);
            return !keys.isEmpty() && qint64(offsets.size())*2*ids.size()<=1000000;
        };
        for(auto id:ids){
            auto dag=anchorDag(id);if(!dag)return false;
            dags.append(dag);
        }
        for(int r=0;r<2;++r){
            if(!include(a.reference[r]))return false;
            for(auto &keys:a.motion[r])if(!include(keys))return false;
        }
        auto ticks=offsets.values();std::sort(ticks.begin(),ticks.end());
        AnchorClock clock;
        QVector<float> world(7*ids.size()),local(world.size());
        for(int offset:ticks){
            qint64 at=qint64(s.shotTicks)+offset;
            if(at<=INT_MIN || at>=INT_MAX)return false;
            clock.tick=int(at);
            float saved[7];
            for(int r=0;r<2;++r){
                auto key=AnchorClock::interpolate(a.reference[r],offset,r);
                memcpy(saved+3*r,key.v,r?16:12);
                for(int i=0;i<ids.size();++i){
                    key=AnchorClock::interpolate(a.motion[r].constFind(ids[i]).value(),offset,r);
                    memcpy(world.data()+7*i+3*r,key.v,r?16:12);
                }
            }
            if(!QtAnchorFrame(ref,ids.size(),dags.constData(),&clock,AnchorClock::sample,saved,world.constData(),local.data()))return false;
            for(int i=0;i<ids.size();++i)for(int r=0;r<2;++r)
                if(inspectAll || presetPart(ids[i],r))
                    AnchorClock::append(pose.animation[r+1][ids[i]],offset,local.constData()+7*i+3*r,r);
        }
        return true;
    }
