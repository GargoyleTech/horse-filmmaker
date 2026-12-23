    bool elementMute(const QString &guid,bool &muted,bool write=false){
        if(guid.isEmpty() || (write && (openRequested || movie)))return false;
        const auto matches=[&](const QString &id,const void *nativeId){
            return id==guid || (nativeId && clipGuid(nativeId)==guid);
        };
        const auto changed=[&](bool current){
            if(!write){muted=current;return false;}
            return muted!=current;
        };
        const auto label=[&]{return muted?tr("Mute"):tr("Unmute");};

        for(auto track=s.tracks.cbegin();track!=s.tracks.cend();++track){
            if(!matches(track->id,track->binding.base.trackId) || !track->binding.setTrack)continue;
            const int lane=track.key();
            auto mix=trackMix(lane);
            if(changed(mix.muted)){
                mix.muted=muted;
                pause();
                history.push(new TrackMixEdit({{lane,mix}},label()));
                timeline->update();
            }
            return true;
        }

        ClipChanges changes;
        bool found=false;
        for(int i=0;i<s.clips.size();++i){
            const auto &clip=s.clips[i];
            const bool onTrack=!clip.lane && matches(clip.trackId,clip.ref.trackId);
            if(!onTrack && !matches(clip.id,clip.ref.clipId))continue;
            if(!clip.ref.write)continue;
            found=true;
            auto state=clip.state;
            auto &value=onTrack?state.trackMuted:state.muted;
            if(changed(value)){
                value=muted;
                changes.insert(i,state);
            }
            if(!write || !onTrack)break;
        }
        if(!changes.isEmpty()){
            pause();
            history.push(new ClipEdit(changes,label()));
            timeline->update();
        }
        return found;
    }
