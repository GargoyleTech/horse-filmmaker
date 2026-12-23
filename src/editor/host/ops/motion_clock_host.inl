// Native ticks throughout. DMETIME_INVALID and the two infinite selection
// endpoints must never appear as the result of arithmetic on a sample.
namespace QtMotionClock {
static bool finiteTick(long long t){return t>-INT_MAX && t<INT_MAX;}
static bool validRange(const int *t){
    return t && t[0]!=INT_MIN && t[0]<=t[1] && t[1]<=t[2] && t[2]<=t[3] &&
        t[1]<INT_MAX && t[2]>-INT_MAX &&
        (t[0]==-INT_MAX)==(t[1]==-INT_MAX) && (t[2]==INT_MAX)==(t[3]==INT_MAX);
}
static bool convert(CDmeClip *clip,int &tick,bool duration){
    // CDmeTimeFrame uses signed 32-bit intermediate times and multiplies
    // by a float before rounding. Check both operations before calling it.
    long long v=tick;
    if(!duration){
        v-=clip->GetStartTime().GetTenthsOfMS();
        if(!finiteTick(v))return false;
        v+=clip->GetTimeOffset().GetTenthsOfMS();
        if(!finiteTick(v))return false;
    }
    float scale=clip->GetTimeScale();
    float scaled=float(v)*scale;
    if(!(scale>0 && double(scaled)>-INT_MAX && double(scaled)<INT_MAX))return false;
    auto time=DmeTime_t(tick);
    tick=(duration?clip->ToChildMediaDuration(time):clip->ToChildMediaTime(time,false)).GetTenthsOfMS();
    return finiteTick(tick);
}
}

// Floating Paste aligns in movie time, then applies retiming in the
// parent space of each destination channels clip.
bool QtMotionShotTick(const QtLog &log,int tick,bool duration,int &out){
    using namespace QtMotionClock;
    auto film=static_cast<CDmeFilmClip*>(log.film);
    auto shot=static_cast<CDmeFilmClip*>(log.shot);
    if(!film || !film->GetTimeFrame() || !finiteTick(tick))return false;
    if(!log.movieLevel && (!shot || !shot->GetTimeFrame()))return false;
    long long t=tick;
    if(!duration)t+=film->GetStartTime().GetTenthsOfMS();
    if(!finiteTick(t))return false;
    out=int(t);
    return convert(film,out,duration) && (log.movieLevel || convert(shot,out,duration));
}
bool QtMotionLayerTick(const QtLog &log,int tick,int &out){
    auto clip=static_cast<CDmeChannelsClip*>(log.clip);
    if(!clip || !clip->GetTimeFrame() || !QtMotionClock::finiteTick(tick))return false;
    out=tick;
    return QtMotionClock::convert(clip,out,false);
}

// Like ToLogTime, movie frame zero is the start of the film. Retail
// ClipStackSelectionToChild (0x4bd120) converts finite sides unclamped.
// Only retime callers need its optional one-tick edge separation.
bool QtMotionRangeTicks(const QtLog &log,const int *absolute,int *out,int shift,int &localShift){
    using namespace QtMotionClock;
    if(!validRange(absolute) || !out || !finiteTick(shift))return false;
    auto film=static_cast<CDmeFilmClip*>(log.film);
    auto shot=static_cast<CDmeFilmClip*>(log.shot);
    auto channel=static_cast<CDmeChannelsClip*>(log.clip);
    if(!film || !shot || !channel)return false;
    int result[4];
    for(int i=0;i<4;++i){
        result[i]=absolute[i];
        if(!finiteTick(result[i]))continue;
        long long t=static_cast<long long>(result[i])+film->GetStartTime().GetTenthsOfMS();
        if(!finiteTick(t))return false;
        result[i]=int(t);
    }
    CDmeClip *stack[]={film,shot,channel};
    for(auto clip:stack){
        if(log.movieLevel && clip==shot)continue;
        if(!clip->GetTimeFrame() || !convert(clip,shift,true))return false;
        for(auto &t:result)if(finiteTick(t) && !convert(clip,t,false))return false;
    }
    if(!validRange(result))return false;
    for(int i=0;i<4;++i)out[i]=result[i];
    localShift=shift;
    return true;
}

// Retail RemapTime (0x262f50) includes both hold endpoints. Whole-layer
// shifts bypass the piecewise mapping in CSetTimeSelectionOperation.
bool QtMotionMapTick(const int *src,const int *dst,int tick,int shift,int &out){
    using namespace QtMotionClock;
    if(!validRange(src) || !validRange(dst) || !finiteTick(tick))return false;
    bool left=src[0]==-INT_MAX,right=src[3]==INT_MAX;
    if(left!=(dst[0]==-INT_MAX) || right!=(dst[3]==INT_MAX))return false;
    auto write=[&](long long t){
        if(!finiteTick(t))return false;
        out=int(t);return true;
    };
    auto translate=[&](int i){return write(static_cast<long long>(tick)+dst[i]-src[i]);};
    if(left && right)return finiteTick(shift) && write(static_cast<long long>(tick)+shift);
    if(tick<src[0])return translate(0);
    if(tick>src[3])return translate(3);
    int i=tick<src[1]?0:tick>src[2]?2:1;
    if(i==1 && (left || right))return translate(left?2:1);
    if(src[i]==src[i+1])return write(dst[i+1]);
    long long from=static_cast<long long>(src[i+1])-src[i];
    long long to=static_cast<long long>(dst[i+1])-dst[i];
    if(from>INT_MAX || to>INT_MAX)return false;
    float fraction=GetFractionOfTimeBetween(DmeTime_t(tick),DmeTime_t(src[i]),DmeTime_t(src[i+1]));
    // DmeTime_t rounds floor(float(ticks) * fraction + 0.5f). Widen
    // before the final add to reject overflow instead of wrapping time.
    if(double(float(to)*fraction)>=INT_MAX)return false;
    auto offset=DmeTime_t(int(to))*fraction;
    return write(static_cast<long long>(dst[i])+offset.GetTenthsOfMS());
}
