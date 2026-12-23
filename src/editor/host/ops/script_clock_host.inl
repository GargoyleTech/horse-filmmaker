// CSFMScriptContext owns an independent time in the shot parent's clock.
// SetCurrentFrame is relative to the shot start, before offset and scale.
// The selected channels evaluate in the shot's media clock instead.
bool QtScriptClock(void *film,void *shot,double fps,int head,int frame,bool set,
                   int &movieTick,int &mediaTick,int &number){
    using namespace QtMotionClock;
    auto movie=static_cast<CDmeFilmClip*>(film);
    auto take=static_cast<CDmeFilmClip*>(shot);
    if(!movie || !take || !movie->GetTimeFrame() || !take->GetTimeFrame() ||
       !(fps>=1 && fps<=10000))return false;
    DmeFramerate_t rate(static_cast<float>(fps));
    const int start=take->GetStartTime().GetTenthsOfMS();
    if(!finiteTick(start))return false;
    int parent;
    if(set){
        // DmeTime_t takes a float frame and rounds to the nearest tick.
        // Allow for the precision of GetFramesPerSecond in the overflow
        // guard, then use the native rational rate for the actual conversion.
        float requested=static_cast<float>(frame);
        double estimate=requested*10000.0/rate.GetFramesPerSecond();
        if(std::fabs(estimate)>=INT_MAX-256.0)return false;
        auto delta=DmeTime_t(requested,rate).GetTenthsOfMS();
        auto sum=static_cast<long long>(start)+delta;
        if(!finiteTick(sum))return false;
        parent=int(sum);
    }else{
        // Mirror movie_host.cpp before the first script frame override.
        auto ticks=std::llround(head*10000.0/fps);
        auto sum=ticks+movie->GetStartTime().GetTenthsOfMS();
        if(!finiteTick(ticks) || !finiteTick(sum))return false;
        parent=int(sum);
        if(!convert(movie,parent,false))return false;
    }
    auto relative=static_cast<long long>(parent)-start;
    int local=parent;
    if(!finiteTick(relative) || !convert(take,local,false))return false;
    // GetCurrentFrame uses the default ROUND_DOWN, unlike sfmApp's
    // GetHeadTimeInFrames which reads the playhead with ROUND_NEAREST.
    number=DmeTime_t(int(relative)).CurrentFrame(rate,ROUND_DOWN);
    movieTick=parent;
    mediaTick=local;
    return true;
}
