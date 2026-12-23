// Timing stays in parent film ticks. Only the ruler and user gestures use frames.
static QString clipGuid(const void *p){return QString::fromLatin1(QByteArray((const char*)p,16).toHex());}
int Clip::filmTime(int f)const{return ref.tick(ref.film,qRound(f*10000./s.fps));}
int Clip::frameAt(int t)const{
    int f=qRound(ref.global(ref.film,t)*s.fps/10000.);
    // First sample whose actual rounded timestamp reaches this boundary.
    if(filmTime(f)<t)++f;
    else if(filmTime(f-1)>=t)--f;
    return f;
}
void Clip::sync(){begin=frameAt(state.start);end=frameAt(state.end());}
static int offFrameTicks(const Clip &clip,int tick,int &frame){
    frame=clip.frameAt(tick);
    const int global=clip.ref.global(clip.ref.film,tick);
    const auto delta=[&](int number){return global-qRound(number*10000./s.fps);};
    int shift=delta(frame);
    if(qAbs(delta(frame-1))<qAbs(shift))shift=delta(--frame);
    return shift;
}
static QString clipFrameAlignment(const Clip &clip){
    QStringList lines;
    auto add=[&](const QString &edge,int tick){
        int frame;
        const int difference=offFrameTicks(clip,tick,frame);
        if(difference)lines<<(difference<0?
            QObject::tr("%1 is %2 ms before frame %3."):
            QObject::tr("%1 is %2 ms after frame %3."))
            .arg(edge).arg(qAbs(difference)/10.,0,'f',1).arg(frame);
    };
    add(QObject::tr("Shot start"),clip.state.start);
    add(QObject::tr("Shot end"),clip.state.end());
    return lines.join('\n');
}
// FormatTime flags shared by the clip tooltip (CQTimelineTrackClipsView::event
// 0x1876c0) and the clip info line (CQTimelineClipRect text 0x167270).
static QString clipTimeText(qint64 ticks){
    return TimeDisplay::format(ticks,s.fps,TimeDisplay::globalMode,true,
        TimeDisplay::StripLeadingZeroes|TimeDisplay::AlwaysShowFraction);
}
// Retail TOOLTIP_FMT and TOOLTIP_OFF_FMT. Start and end are movie times.
// Duration and offset are the clip's own media values, unscaled, as in retail.
static QString clipInfoToolTip(const Clip &clip,const ClipState &state){
    QString type=QObject::tr("Clip");
    if(!clip.lane)type=QObject::tr("Film Clip");
    else if(clip.clipType=="DmeChannelsClip")type=QObject::tr("Channel Clip");
    else if(clip.clipType=="DmeSoundClip" || (clip.clipType.isEmpty() && !clip.wave.isEmpty()))type=QObject::tr("Sound Clip");
    else if(!clip.clipType.isEmpty())type=QObject::tr("Effects Clip");
    int frame=0;
    const bool startOff=!clip.lane && offFrameTicks(clip,state.start,frame);
    const bool endOff=!clip.lane && offFrameTicks(clip,state.end(),frame);
    const auto movie=[&](int tick){return clipTimeText(clip.ref.global(clip.ref.film,tick));};
    const auto row=[](const QString &label,const QString &value){
        return QString("<tr><td>%1</td><td align=\"right\">%2</td></tr>").arg(label,value);
    };
    const QString name=clip.name.toHtmlEscaped();
    QString text=startOff || endOff?
        QString("<table><tr><td colspan=2><b>%1 - OFF FRAME</b><br>%2</td></tr>").arg(type,name):
        QString("<b>%1:</b><br>%2<table>").arg(type,name);
    const QString off=QObject::tr(" (OFF):");
    text+=row(QObject::tr("Start")+(startOff?off:":"),movie(state.start));
    text+=row(QObject::tr("End")+(endOff?off:":"),movie(state.end()));
    text+=row(QObject::tr("Duration:"),clipTimeText(state.duration));
    text+=row(QObject::tr("Offset:"),clipTimeText(state.offset));
    text+=row(QObject::tr("Scale:"),QString::number(clip.ref.scale,'f',2));
    return text+"</table>";
}
// "scale %1 offset %2 duration %3" with offset and duration converted to
// the parent's time (FromCurrentMediaDuration) in the global time format.
static QString clipInfoLine(const Clip &clip,const ClipState &state,float scale){
    const double parentScale=qIsFinite(clip.ref.parentScale) && clip.ref.parentScale>0?clip.ref.parentScale:1.;
    return QObject::tr("scale %1 offset %2 duration %3")
        .arg(qAbs(scale)<.000111?0.:scale,0,'f',2)
        .arg(clipTimeText(qRound64(state.offset/parentScale)))
        .arg(clipTimeText(qRound64(state.duration/parentScale)));
}
static const Clip *soundOwner(const QtClipRef &ref){
    if(ref.ownerShot)for(const auto &c:s.clips)if(!c.lane && c.ref.clip==ref.ownerShot)return &c;
    return nullptr;
}
static void readClipLabel(Clip &clip);
void QtClip(int lane,const char *track,const char *name,const QtClipRef &ref,const ClipState &state,const char *wave,const char *alias){
    Clip c;
    c.ref=ref;c.showWave=ref.showWave;c.state=c.original=state;c.lane=lane;
    c.mix=c.baseMix={ref.sourceGain,ref.fadeIn,ref.fadeOut};
    c.name=utf(name);c.track=utf(track);c.wave=utf(wave);
    if(ref.gameSound){c.gameAlias=utf(alias?alias:"");c.gamePitch=qRound(ref.pitch*100);c.gameLevel=ref.soundLevel;}
    c.id=clipGuid(ref.clipId);c.trackId=clipGuid(ref.trackId);c.timeId=clipGuid(ref.timeId);
    readClipLabel(c);
    c.sync();s.clips.append(c);s.lanes=qMax(s.lanes,lane);
}
typedef QMap<int,ClipState> ClipChanges;
static void syncGeneratedSpans();
static void applyClips(const ClipChanges &changes){
    bool film=false,audio=false;
    for(auto i=changes.constBegin();i!=changes.constEnd();++i){
        Clip &c=s.clips[i.key()];
        if(c.state==i.value())continue;
        c.state=i.value();c.sync();c.ref.write(c.ref,c.state);
        if(c.lane){s.tracks[c.lane].binding.muted=c.state.trackMuted;audio=true;}else film=true;
    }
    if(film){
        // All shot time frames have been updated, including both sides of a
        // roll. Nested clips keep their local keys and only need a new span.
        for(auto &c:s.clips)if(c.ref.ownerShot){c.sync();audio=true;}
        syncGeneratedSpans();++s.clipRevision;
    }
    if(audio)++s.audioRevision;
    if(film || audio)++s.revision;
}
class ClipEdit:public QUndoCommand {
    ClipChanges before,after;
public:
    ClipEdit(const ClipChanges &change,const QString &label):after(change){
        setText(label);
        for(auto i=change.constBegin();i!=change.constEnd();++i)before.insert(i.key(),s.clips[i.key()].state);
    }
    void undo(){applyClips(before);}
    void redo(){applyClips(after);}
};
// RollStart/RollEnd: an in/out cut drag (hits 9-13). SlideClip and
// ScaleClip: the Clip Roll Stick Roll (15) and Clip Scale (16) body drags.
enum EditKind {MoveClip,TrimStart,TrimEnd,SlipMedia,RollStart,RollEnd,SlideClip,ScaleClip};
static int neighbour(int index,int direction){
    const Clip &ref=s.clips[index];int best=-1;
    for(int i=0;i<s.clips.size();++i){
        const Clip &c=s.clips[i];
        if(i==index || c.trackId!=ref.trackId)continue;
        if(direction<0 && c.state.end()<=ref.state.start && (best<0 || c.state.end()>s.clips[best].state.end()))best=i;
        if(direction>0 && c.state.start>=ref.state.end() && (best<0 || c.state.start<s.clips[best].state.start))best=i;
    }
    return best;
}
static void trimLeft(ClipState &state,int start){
    // CDmeTimeFrame maps t to (t - start + offset) * scale.
    // Moving start and offset together keeps the source under every surviving frame.
    int delta=start-state.start;state.duration-=delta;state.offset+=delta;state.start=start;
}
static ClipChanges editPlacementAt(int index,EditKind action,int target){
    ClipChanges changes;
    if(index<0 || index>=s.clips.size())return changes;
    const Clip &c=s.clips[index];
    ClipState a=c.state;
    int prev=neighbour(index,-1),next=neighbour(index,1);
    int lo=c.filmTime(0),hi=c.filmTime(s.count);
    if(auto owner=soundOwner(c.ref)){
        lo=c.filmTime(qMax(0,owner->begin));
        hi=c.filmTime(qMin(s.count,owner->end));
    }
    if(!c.lane && prev>=0)lo=s.clips[prev].state.end();
    if(!c.lane && next>=0)hi=s.clips[next].state.start;
    int left=qMin(lo,a.start),right=qMax(hi,a.end());
    if(action==SlipMedia){
        qint64 offset=qint64(a.offset)+target-a.start;
        if(offset<=-INT_MAX || offset>=INT_MAX)return {};
        a.offset=int(offset);
    }else if(action==MoveClip){
        a.start=qBound(left,target,right-a.duration);
    }else if(action==TrimStart || action==RollStart){
        int maxStart=qMin(a.end()-1,c.filmTime(c.end-1));
        if(action==RollStart && prev>=0 && s.clips[prev].state.end()==a.start){
            const auto &p=s.clips[prev];ClipState b=p.state;
            int cut=qBound(qMin(a.start,qMax(b.start+1,p.filmTime(p.begin+1))),target,maxStart);
            b.duration=cut-b.start;trimLeft(a,cut);changes[prev]=b;
        }else trimLeft(a,qBound(left,target,maxStart));
    }else{
        int minEnd=qMax(a.start+1,c.filmTime(c.begin)+1);
        if(action==RollEnd && next>=0 && s.clips[next].state.start==a.end()){
            const auto &n=s.clips[next];ClipState b=n.state;
            int cut=qBound(minEnd,target,qMax(a.end(),qMin(b.end()-1,n.filmTime(n.end-1))));
            a.duration=cut-a.start;trimLeft(b,cut);changes[next]=b;
        }else a.duration=qBound(minEnd,target,right)-a.start;
    }
    if(a==c.state || a.duration<=0 || c.frameAt(a.start)>=c.frameAt(a.end()))return ClipChanges();
    changes[index]=a;
    return changes;
}
// Menu commands still specify a displacement in whole frames.
static ClipChanges editPlacement(int index,EditKind action,int frames){
    if(!frames || index<0 || index>=s.clips.size())return {};
    const auto &c=s.clips[index];
    int edge=(action==RollEnd || action==TrimEnd)?c.end:c.begin;
    qint64 target=c.filmTime(edge+frames);
    if(action==MoveClip || action==SlipMedia)target+=qint64(c.state.start)-c.filmTime(edge);
    if(target<=-INT_MAX || target>=INT_MAX)return {};
    return editPlacementAt(index,action,int(target));
}
static ClipChanges reorderShot(int from,int to){
    ClipChanges result;
    if(from==to || from<0 || to<0 || s.clips[from].lane || s.clips[to].lane)return result;
    auto a=s.clips[from].state,b=s.clips[to].state;
    bool forward=a.start<b.start;
    for(int i=0;i<s.clips.size();++i){
        const Clip &c=s.clips[i];
        if(c.lane || i==from)continue;
        auto item=c.state;
        if(forward && item.start>a.start && item.start<=b.start)item.start-=a.duration;
        else if(!forward && item.start>=b.start && item.start<a.start)item.start+=a.duration;
        else continue;
        result[i]=item;
    }
    a.start=forward?b.end()-a.duration:b.start;
    result[from]=a;return result;
}
static void storeClips(QSettings &out){
    out.beginGroup("Clips");
    for(const auto &c:s.clips)if(!c.added && c.state!=c.original){
        auto a=c.state;
        QByteArray data;
        QDataStream stream(&data,QIODevice::WriteOnly);
        stream<<qint32(a.start)<<qint32(a.duration)<<qint32(a.offset)<<a.muted<<a.trackMuted;
        out.setValue(c.id,data);
    }
    out.endGroup();
}
static bool readClips(QSettings &in,ClipChanges &result){
    in.beginGroup("Clips");QStringList names=in.childKeys();
    QMap<QString,bool> trackMute;
    QList<QPair<int,int> > film;
    for(int i=0;i<s.clips.size();++i){
        auto &c=s.clips[i];if(c.added)continue;ClipState a=c.original;
        if(names.removeOne(c.id)){
            QByteArray bytes=in.value(c.id).toByteArray();
            if(bytes.size()!=14)return false;
            QDataStream stream(bytes);
            stream>>a.start>>a.duration>>a.offset>>a.muted>>a.trackMuted;
            if(stream.status()!=QDataStream::Ok || a.duration<=0 || qint64(a.start)+a.duration>INT_MAX ||
               qint64(a.offset)+a.duration>INT_MAX || a.start<qMin(c.original.start,c.filmTime(0)) ||
               a.end()>qMax(c.original.end(),c.filmTime(s.count)))return false;
        }
        if(trackMute.contains(c.trackId) && trackMute.value(c.trackId)!=a.trackMuted)return false;
        trackMute[c.trackId]=a.trackMuted;
        if(!c.lane)film.append(qMakePair(a.start,a.end()));
        if(a!=c.state)result[i]=a;
    }
    in.endGroup();
    std::sort(film.begin(),film.end());
    for(int i=1;i<film.size();++i)if(film[i].first<film[i-1].second)return false;
    return names.isEmpty();
}
