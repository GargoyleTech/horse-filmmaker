    // AddKeysToPreset stores times in the shot's clock relative to the
    // playhead. The logs themselves are in their individual clip clocks.
    QString captureAnimated(const FaceLibrary &lib,UserPresets::Pose &pose,bool update=false){
        int bounds[6]={};
        if(!animatedPresets->isChecked() || !timeline->motionSelection(bounds) || bounds[3]<bounds[0] ||
           shown!=s.frame || s.shotId!=lib.shot)
            return tr("Enable Animated and Anchored Presets and select a time range in the Motion Editor.");
        UserPresets::Pose next;next.name=pose.name;next.id=pose.id;
        int budget=1000000;
        auto read=[&](int part,QString name,QString id){
            if(name.isEmpty() || id.isEmpty())return false;
            if(part){
                auto t=transforms.constFind(id);
                if(t==transforms.constEnd() || t->shot!=s.shotId || currentLink(id).flags)return false;
                auto motion=t->part(part-1);
                if(!motion || !motion->animated)return false;
                id=motion->id;
            }
            Procedural::Channel ch;
            if(!ch.bindSelection(id,bounds,false) || !QtLensActive(ch.log,bounds[0]) || !QtLensActive(ch.log,bounds[3]) ||
               ch.edge[3]<=ch.edge[0] || ch.width!=(part?part+2:1))return false;
            Samples data;
            if(ch.keys.isEmpty() && !ch.log.below){
                auto value=ch.neutral;
                if(!part)if(auto c=curveFor(id))value.v[0]=c->sample(ch.tick(s.frame));
                value.tick=0;data.append(value);
            }else{
                auto append=[&](PoseKey value){
                    qint64 time=qint64(QtAnimationTick(ch.log,value.tick,false))-s.shotTicks;
                    if(time<=INT_MIN || time>=INT_MAX || --budget<0)return false;
                    value.tick=int(time);value.curve=0; // presets store samples without per-key curve metadata
                    if(!data.isEmpty() && value.tick<=data.last().tick){
                        if(value.tick==data.last().tick && value==data.last())return true;
                        return false;
                    }
                    data.append(value);return true;
                };
                auto copied=ch.selection(budget);
                if(copied.isEmpty())return false;
                for(auto key:copied)if(!append(key))return false;
            }
            if(!part)if(auto c=curveFor(id);c && c->model==-1)
                for(auto &key:data)if(!normalizedScenePreset(*c,key.v[0]))return false;
            if(!UserPresets::validSamples(part,data))return false;
            next.animation[part].insert(name,data);
            return true;
        };
        if(update){
            // Re-record exactly the saved mask. A missing or locked track
            // must not silently delete a previously saved array.
            for(int part=0;part<3;++part)for(auto name:pose.animation[part].keys())
                if(!read(part,name,lib.animatedId(part,name)))
                    return tr("Unable to update %1 for this time range.").arg(name);
        }else{
            if(scalars->isChecked())for(auto id:lib.channels)if(presetScalars.contains(id)){
                auto c=curveFor(id);
                if(!c || !read(0,presetChannelName(*c),id))return tr("Cannot capture a control in the selected range. Check its value limits.");
            }
            for(int r=0;r<2;++r)
                for(auto it=lib.boneNames[r].constBegin();it!=lib.boneNames[r].constEnd();++it){
                    if(presetPart(it.key(),r) && !read(r+1,it.value(),it.key()))
                        return tr("Cannot capture %1 in the selected range.").arg(it.value());
                }
        }
        pose=next;return {};
    }
