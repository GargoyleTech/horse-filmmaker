    // BuildSnaps_198f60 and FindSnap_198230. Test the actual movie tick
    // before rounding to a frame. Equal distances retain insertion order.
    bool snapClips=true,showSnapMarker=false;
    void bumpClips(int step){
        if(mode || dragClip>=0 || auxDrag || dragMark>=0 || scrubbing || panning)return;
        if(clipSelection()<0){bumpAux(step);return;}
        // Undo scopes of clipactions_r13 (the menu captions stay longer).
        changeClips(moveClipGroup(step),step<0?tr("Bump Clip Back 1 Frame"):tr("Bump Clip Forward 1 Frame"));
    }
    QString clipSnapText;
    int clipSnapTick=0;
    // CDragClipOperation / CDragParentClipEdgeOperation m_snaps: every
    // candidate, ticked on the upper ruler by DrawMarks_19d420.
    QVector<qint64> clipSnapCandidates;
    qint64 clipDropTarget(const Clip &c,int px,int press,EditKind op,int modeNumber){
        clipSnapText.clear();clipSnapCandidates.clear();
        const bool move=op==MoveClip;
        const bool tail=op==TrimEnd || op==RollEnd;
        const int edge=tail?c.state.end():c.state.start;
        const int origin=c.ref.global(c.ref.film,edge);
        auto mouseTime=[&](int x){
            return qRound64((left+double(x-gut())*span/timeWidth())*10000./s.fps);
        };
        qint64 candidate=origin+mouseTime(px)-mouseTime(press);
        // Moving a film clip always uses whole frames (0x193010).
        // A parent-shot handle drag frame-snaps film clips in every mode
        // (CDragParentClipEdgeOperation::OnMouseMove 0x195320).
        const bool frames=!c.lane && modeNumber==1 && !parentEdge?false:snapToFrame || (!c.lane && (move || modeNumber));
        auto grid=[&](qint64 tick){return qRound64(qRound64(tick*s.fps/10000.)*10000./s.fps);};
        qint64 result=frames?grid(candidate):candidate;
        // The in/out (CDragClipInOutOperation) and body (CDragClipBodyOperation)
        // drags never fill m_snaps: they only round to frames.
        if(snapClips && (op==MoveClip || op==TrimStart || op==TrimEnd)){
            qint64 best=qRound64(4.*span*10000./(timeWidth()*s.fps))+1;
            auto consider=[&](qint64 tick,const QString &label){
                if(!clipSnapCandidates.contains(tick))clipSnapCandidates.append(tick);
                qint64 distance=qAbs(tick-candidate);
                if(distance>=best || (frames && tick!=grid(tick)))return;
                best=distance;result=tick;clipSnapText=label;
            };
            // SoftSnapRec::GetDescription_197850: zero (1), head (2), the
            // current clip's bounds (4), other clips (8) with the film track's
            // shots (0x10) and their own start or end in seconds, bookmarks
            // (0x40) and the dragged clip's media range (0x200).
            auto seconds=[](qint64 tick){return QString::number(tick/10000.,'f',3);};
            if(move)consider(0,tr("[ zero ]"));
            consider(motionTick(s.frame),tr("[ head ]"));
            if(auto owner=soundOwner(c.ref)){
                consider(owner->ref.global(owner->ref.film,owner->state.start),tr("[ start ]"));
                consider(owner->ref.global(owner->ref.film,owner->state.end()),tr("[ end ]"));
            }else{
                consider(0,tr("[ start ]"));consider(motionTick(s.count),tr("[ end ]"));
            }
            auto edges=[&](const Clip &other){
                const QString start=other.lane?tr("'%1' start [ %2 ]"):tr("Shot: '%1' start [ %2 ]");
                const QString end=other.lane?tr("'%1' end [ %2 ]"):tr("Shot: '%1' end [ %2 ]");
                consider(other.ref.global(other.ref.film,other.state.start),start.arg(other.name,seconds(other.state.start)));
                consider(other.ref.global(other.ref.film,other.state.end()),end.arg(other.name,seconds(other.state.end())));
            };
            if(!move)for(const auto &other:s.clips)
                if(other.lane && other.id!=c.id && hasClip(other.id))edges(other);
            if(!move && clipIds.size()>1)for(const auto *other:selectedAux())
                if(other->id!=c.id)edges(*other);
            if(!insideClip() && (move || c.lane))for(const auto &other:s.clips)
                if(!other.lane && other.id!=c.id && !(move && hasClip(other.id)))edges(other);
            if(auto track=currentMarks())for(const auto &m:track->marks())
                consider(track->host.convert(track->host,m.tick,true),tr("[ bookmark ]"));
            // GetSnapFlags_191f40 adds media bounds for ordinary trims on a
            // track group when frame snapping is off.
            if(c.lane && !frames && (modeNumber==1 || modeNumber==5) && c.ref.mediaRange){
                int begin,end;
                if(c.ref.mediaRange(c.ref.clip,begin,end)){
                    consider(c.ref.global(c.ref.film,begin),tr("'%1' media start [ %2 ]").arg(c.name,seconds(begin)));
                    consider(c.ref.global(c.ref.film,end),tr("'%1' media end [ %2 ]").arg(c.name,seconds(end)));
                }
            }
            if(c.lane && !frames && (modeNumber==1 || modeNumber==5) && !c.wave.isEmpty()){
                const auto wave=waves.constFind(c.wave);
                const double rate=double(c.ref.scale)*c.ref.pitch;
                if(wave!=waves.constEnd() && wave->rate>0 && wave->channels>0 && rate>0 && qIsFinite(rate)){
                    // EstimateMediaRange_17e680 supplies source zero and EOF.
                    // Invert the waveform clock, then map through the parent clips.
                    const double sourceStart=double(c.state.start)-c.state.offset;
                    const double duration=wave->count()*10000./(wave->rate*rate);
                    auto mediaEdge=[&](double tick,const QString &label){
                        if(tick<=-INT_MAX || tick>=INT_MAX)return;
                        consider(c.ref.global(c.ref.film,qRound(tick)),label.arg(c.name,seconds(qRound(tick))));
                    };
                    mediaEdge(sourceStart,tr("'%1' media start [ %2 ]"));
                    mediaEdge(sourceStart+duration,tr("'%1' media end [ %2 ]"));
                }
            }
        }
        result=qBound(qint64(-INT_MAX+1),result,qint64(INT_MAX-1));
        clipSnapTick=int(result);
        return result==origin?edge:c.ref.tick(c.ref.film,int(result));
    }
    void previewClipDrag(QPoint pos){
        syncedPreview.clear();
        previewPictureDrag(pos);
        if(!followPicture(preview,syncedPreview,true)){
            preview.clear();syncedPreview.clear();clipSnapText.clear();
        }
    }
    void previewPictureDrag(QPoint pos){
        clipSnapText.clear();
        if(reorder){clipSnapCandidates.clear();preview=reorderShot(dragClip,clipAt(pos));return;}
        const auto &c=s.clips[dragClip];
        // In/out and slide drags of film clips round to frames.
        const int target=int(clipDropTarget(c,pos.x(),clipX,action,
            inOutMode?inOutMode:action==SlideClip?15:trimMode));
        if(inOutMode){inOutY=pos.y();preview=inOutPreview(target);return;}
        if(action==SlideClip){preview=slidePreview(target);return;}
        if(action==ScaleClip){preview=scalePreview(pos.x());return;}
        if(trimMode){
            preview=edgePreview(target);
            if(!preview.contains(dragClip)){clipSnapText.clear();return;}
            const auto applied=preview.value(dragClip);
            if(rippleEdge && trimMode<=3){
                // The view follows the drag while the incoming cut stays
                // anchored in movie time. Draw the guide on that cut.
                if(qint64(c.state.start)+c.state.duration-applied.duration!=target)
                    clipSnapText.clear();
                clipSnapTick=c.ref.global(c.ref.film,applied.start);
            }else if((trimMode>4?applied.end():applied.start)!=target)clipSnapText.clear();
            return;
        }
        preview=clipIds.size()>1 && action==MoveClip?moveClipGroupTicks(dragClip,target):
            editPlacementAt(dragClip,action,target);
        // Do not advertise a snap if an adjacent shot or parent blocked it.
        const auto applied=preview.value(dragClip,c.state);
        if((action==RollEnd || action==TrimEnd?applied.end():applied.start)!=target)clipSnapText.clear();
    }
