namespace SessionFile {
static QByteArray rippleShotData(const QByteArray &data,const Clip &clip,const ClipState &after,
                                 float newScale=0,bool before=false){
    if(clip.lane || clip.added || after.duration<=0 ||
       after.muted!=clip.state.muted || after.trackMuted!=clip.state.trackMuted)
        throw std::runtime_error("Select a movie shot with a positive duration.");

    dmx::Document src(dmx::Bytes(data.begin(),data.end()));
    if(src.nodes.empty())throw std::runtime_error("The session is empty.");
    if(auto overlay=src[0].find(overlayName))
        if(overlay->kind!=6 || !src.binary(*overlay).empty())
            throw std::runtime_error("Restore the session's editor settings before rippling a shot.");

    auto element=[&](int id,dmx::View type){
        return id>0 && src[id].type==type;
    };
    auto number=[&](int id,const char *key,int kind,double fallback){
        auto field=src[id].find(key);
        if(!field){
            if(qIsFinite(fallback))return fallback;
            throw std::runtime_error("A clip is missing required timing or track data.");
        }
        if(field->kind!=kind)throw std::runtime_error("Unsupported timing or track data.");
        return src.number(*field);
    };
    auto tick=[&](int tf,const char *key){
        return qint64(number(tf,key,7,qQNaN()));
    };
    auto timeFrame=[&](int id){
        auto field=src[id].find("timeFrame");
        int tf=src[id].ref("timeFrame");
        if(!field || field->kind!=1 || !element(tf,"DmeTimeFrame"))
            throw std::runtime_error("A clip has no supported time frame.");
        return tf;
    };
    auto safeTick=[](double value){
        if(!qIsFinite(value) || value<=-INT_MAX || value>=INT_MAX)
            throw std::runtime_error("The ripple would exceed the session time limit.");
        qint64 result=qRound64(value);
        if(result<=-INT_MAX || result>=INT_MAX)
            throw std::runtime_error("The ripple would exceed the session time limit.");
        return result;
    };

    int film=src[0].ref("activeClip");
    if(!element(film,"DmeFilmClip"))throw std::runtime_error("Could not find the active movie.");
    int group=src[film].ref("subClipTrackGroup");
    if(!element(group,"DmeTrackGroup"))throw std::runtime_error("Could not find the active film track group.");
    int track=-1;
    for(int id:src[group].refs("tracks")){
        if(!element(id,"DmeTrack") || number(id,"clipType",2,0)!=3)continue;
        if(track>=0)throw std::runtime_error("The movie has multiple picture tracks.");
        track=id;
    }
    if(track<0 || clipGuid(src[track].guid.data())!=clip.trackId)
        throw std::runtime_error("Could not find the selected film track.");

    TrackOwners owners(src);
    auto privateTime=[&](int id,int tf){
        if(owners.placements[id]!=1 || owners.timing[tf]!=1)
            throw std::runtime_error("A clip shares its placement or time frame.");
    };
    if(owners.placements[group]!=1 || owners.placements[track]!=1)
        throw std::runtime_error("The selected film track is shared.");
    int movieTime=timeFrame(film);
    qint64 movieStart=tick(movieTime,"start"),movieOffset=tick(movieTime,"offset");
    qint64 duration=tick(movieTime,"duration");
    const float movieScale=float(number(movieTime,"scale",3,1));
    if(!qIsFinite(movieScale) || movieScale<=0 || duration<=0 ||
       !qIsFinite(s.fps) || s.fps<=0 || s.fps>10000)
        throw std::runtime_error("Ripple trimming requires a movie with a positive time scale and valid frame rate.");
    if(movieScale!=clip.ref.parentScale)
        throw std::runtime_error("The movie's time scale has changed.");
    // CDmeTimeFrame adds the offset before scaling. DmeTime_t rounds
    // the scaled float to an integer tick in both conversion directions.
    auto mediaTick=[&](qint64 elapsed){
        return std::floor(float(movieOffset+elapsed)*movieScale+.5f);
    };
    auto toMovieMedia=[&](qint64 elapsed){
        safeTick(movieStart+elapsed);
        safeTick(movieOffset+elapsed);
        return safeTick(mediaTick(elapsed));
    };
    const qint64 movieBegin=toMovieMedia(0),movieEnd=toMovieMedia(duration);

    struct Placement {
        int id,tf;
        qint64 start,end,nextStart,nextEnd;
    };
    QVector<Placement> shots;
    int selected=-1;
    auto children=src[track].find("children");
    if(!children || children->kind!=15 || !children->strings.empty())
        throw std::runtime_error("Unsupported film track references.");
    for(int id:children->refs){
        if(!element(id,"DmeFilmClip") || id==film)
            throw std::runtime_error("Unsupported item on the film track.");
        int tf=timeFrame(id);
        qint64 start=tick(tf,"start"),end=safeTick(start+tick(tf,"duration"));
        if(start<=-INT_MAX || end<=start)
            throw std::runtime_error("The film track contains an invalid shot duration.");
        if(clipGuid(src[id].guid.data())==clip.id){
            if(selected>=0)throw std::runtime_error("The selected shot occurs more than once on the film track.");
            selected=id;
        }
        shots.append({id,tf,start,end,start,end});
    }
    std::sort(shots.begin(),shots.end(),[](const Placement &a,const Placement &b){return a.start<b.start;});
    auto chosen=std::find_if(shots.begin(),shots.end(),[&](const Placement &p){return p.id==selected;});
    if(chosen==shots.end())throw std::runtime_error("Could not find the selected shot.");
    qint64 oldOffset=tick(chosen->tf,"offset");
    float oldScale=float(number(chosen->tf,"scale",3,1));
    float scale=newScale==0?oldScale:newScale;
    if(chosen->start!=clip.state.start || chosen->end-chosen->start!=clip.state.duration ||
       oldOffset!=clip.state.offset || oldScale!=clip.ref.scale)
        throw std::runtime_error("The selected shot's timing has changed.");
    if(!qIsFinite(scale) || scale<=0 || !qIsFinite(oldScale) || oldScale<=0)
        throw std::runtime_error("Unsupported shot time scale.");
    chosen->nextStart=safeTick(after.start);
    chosen->nextEnd=safeTick(qint64(after.start)+after.duration);
    safeTick(double(after.offset)*scale);
    safeTick(double(qint64(after.offset)+after.duration)*scale);
    if(chosen->nextStart<movieBegin)
        throw std::runtime_error("The ripple would move the shot before the movie starts.");

    const qint64 delta=before?chosen->nextStart-chosen->start:chosen->nextEnd-chosen->end;
    const qint64 pivot=before?chosen->start:chosen->end;
    const double ticksPerFrame=10000./s.fps;
    if(!qIsFinite(ticksPerFrame))throw std::runtime_error("Invalid movie frame rate.");
    auto snap=[&](qint64 time){
        safeTick(time);
        const qint64 unscaled=safeTick(std::floor(float(time)/movieScale+.5f));
        const qint64 elapsed=safeTick(unscaled-movieOffset);
        safeTick(movieStart+elapsed);
        const qint64 frame=safeTick(elapsed*s.fps/10000.);
        return toMovieMedia(safeTick(frame*10000./s.fps));
    };
    qint64 previous=-INT_MAX,newPrevious=-INT_MAX,requiredEnd=movieEnd;
    DmxWriter out;out.import(src,data);
    for(auto &shot:shots){
        if(shot.start<previous)throw std::runtime_error("The movie contains overlapping shots.");
        previous=shot.end;
        if(shot.id!=selected && delta && (before?shot.start<chosen->start:shot.start>chosen->start)){
            shot.nextStart=snap(shot.start+delta);
            shot.nextEnd=snap(shot.nextStart+shot.end-shot.start);
            if(shot.nextStart<movieBegin)
                throw std::runtime_error("The ripple would move a shot before the movie starts.");
        }
        if(shot.nextStart<newPrevious || shot.nextEnd<=shot.nextStart)
            throw std::runtime_error("The ripple would create overlapping or empty shots.");
        newPrevious=shot.nextEnd;
        if(shot.nextStart!=shot.start || shot.nextEnd!=shot.end || shot.id==selected){
            privateTime(shot.id,shot.tf);
            requiredEnd=qMax(requiredEnd,shot.nextEnd);
            if(shot.nextStart!=shot.start)out.setTick(src,shot.tf,shot.tf,"start",int(shot.nextStart));
            if(shot.nextEnd-shot.nextStart!=shot.end-shot.start)
                out.setTick(src,shot.tf,shot.tf,"duration",int(safeTick(shot.nextEnd-shot.nextStart)));
        }
    }
    if(after.offset!=oldOffset)out.setTick(src,chosen->tf,chosen->tf,"offset",int(safeTick(after.offset)));
    if(scale!=oldScale)out.replaceField(src,chosen->tf,"scale",3,real(scale));

    // Retail edge drags associate synchronized track clips by their start
    // in the original picture clip's media time. Gaps move with the cut.
    owners.mapSynced(out,src,film,[&](qint64 start,qint64 length){
        auto associated=std::upper_bound(shots.cbegin(),shots.cend(),start,
            [](qint64 time,const Placement &shot){return time<shot.start;});
        qint64 target=start;
        if(associated!=shots.cbegin() && start<(associated-1)->end){
            --associated;
            if(associated->id==selected){
                double media=double(start-chosen->start+oldOffset)*oldScale;
                target=safeTick(media/scale+chosen->nextStart-after.offset);
            }else target+=associated->nextStart-associated->start;
        }else if(before?start<pivot:start>=pivot)target+=delta;
        if(target!=start && start<movieEnd && start+length>movieBegin)
            requiredEnd=qMax(requiredEnd,safeTick(target+length));
        return target;
    });

    if(requiredEnd>movieEnd){
        if(owners.timing[movieTime]!=1)throw std::runtime_error("The movie time frame is shared.");
        // Inverting a rounded endpoint can land short. Find the first
        // duration whose native clamped media end covers the edited clips.
        qint64 length=duration+1;
        qint64 upper=qint64(INT_MAX)-1-qMax(qint64(0),qMax(movieStart,movieOffset));
        while(length<upper){
            const qint64 middle=length+(upper-length)/2;
            if(double(mediaTick(middle))>=requiredEnd)upper=middle;
            else length=middle+1;
        }
        if(toMovieMedia(safeTick(length))<requiredEnd)
            throw std::runtime_error("The ripple would exceed the session time limit.");
        const double frames=std::ceil(length/ticksPerFrame);
        if(frames<1 || frames>=INT_MAX)throw std::runtime_error("The ripple would exceed the session frame limit.");
        out.setTick(src,movieTime,movieTime,"duration",int(length));
    }
    return out.encode();
}
} // namespace SessionFile
