// CQGraphEditorManipulation::SetKeyTime_c5e40 converts frame numbers
// through the shot and channel time frames. Absolute times round once.
// Offsets multiply the integral duration of one document frame.
int QtGraphNumberLocal(const QtLog &b,int tick){
    auto film=static_cast<CDmeFilmClip*>(b.film);
    auto shot=static_cast<CDmeFilmClip*>(b.shot);
    auto clip=static_cast<CDmeChannelsClip*>(b.clip);
    auto local=clip->FromChildMediaTime(DmeTime_t(tick),false);
    auto start=film==shot?film->GetStartTime():film->FromChildMediaTime(shot->GetStartTime(),false);
    if(!b.movieLevel)local=shot->FromChildMediaTime(local,false);
    return (film->FromChildMediaTime(local,false)-start).GetTenthsOfMS();
}
bool QtGraphNumberTick(const QtLog &b,int tick,int op,float operand,int &result){
    auto film=static_cast<CDmeFilmClip*>(b.film);
    auto shot=static_cast<CDmeFilmClip*>(b.shot);
    auto clip=static_cast<CDmeChannelsClip*>(b.clip);
    if(!film || !shot || !clip || !std::isfinite(operand) || !(b.fps>=1 && b.fps<=10000))return false;
    DmeFramerate_t fps((float)b.fps);
    auto safe=[](double t){return t>INT_MIN+128. && t<INT_MAX-128.;};
    // The DmeTime operators are unchecked 32-bit arithmetic. Validate
    // each user-controlled conversion, including the nested clip scales.
    auto child=[&](CDmeClip *c,DmeTime_t t,DmeTime_t &out,bool duration){
        double v=t.GetTenthsOfMS();
        if(!duration){
            v-=c->GetStartTime().GetTenthsOfMS();
            if(!safe(v))return false;
            v+=c->GetTimeOffset().GetTenthsOfMS();
        }
        if(!safe(v) || !safe(v*c->GetTimeScale()))return false;
        out=duration?c->ToChildMediaDuration(t):c->ToChildMediaTime(t,false);
        return true;
    };
    DmeTime_t time(0);
    if(op==2){
        auto frame=fps.GetTimePerFrame();
        if(!safe(frame.GetTenthsOfMS()*double(operand)))return false;
        time=frame*operand;
        if(!child(film,time,time,true) || (!b.movieLevel && !child(shot,time,time,true)) || !child(clip,time,time,true))return false;
        if(!safe(double(tick)+time.GetTenthsOfMS()))return false;
        time+=DmeTime_t(tick);
    }else if(op==1){
        if(!safe(double(operand)*10000./fps.GetFramesPerSecond()))return false;
        auto frame=DmeTime_t(operand,fps);
        auto start=film==shot?film->GetStartTime():film->FromChildMediaTime(shot->GetStartTime(),false);
        if(!safe(double(frame.GetTenthsOfMS())+start.GetTenthsOfMS()))return false;
        time=start+frame;
        if(!child(film,time,time,false) || (!b.movieLevel && !child(shot,time,time,false)) || !child(clip,time,time,false))return false;
    }else{
        // SetKeyTimes_73cd30 scales in the parent time of the channel
        // around the shot origin. Movie-level channels use film media time.
        auto parent=clip->FromChildMediaTime(DmeTime_t(tick),false);
        auto origin=film==shot?film->ToChildMediaTime(film->GetStartTime(),false):shot->GetStartTime();
        if(!b.movieLevel){
            origin=shot->ToChildMediaTime(origin,false);
            if(!child(clip,origin,origin,true))return false;
        }
        double d=double(parent.GetTenthsOfMS())-origin.GetTenthsOfMS();
        if(!safe(d) || !safe(d*operand))return false;
        auto delta=(parent-origin)*operand;
        if(!safe(double(delta.GetTenthsOfMS())+origin.GetTenthsOfMS()))return false;
        if(!child(clip,delta+origin,time,false))return false;
    }
    result=time.GetTenthsOfMS();
    return true;
}
