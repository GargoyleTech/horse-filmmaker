// CMovieDoc::StickInClip, RollInClip, StickOutClip and RollOutClip
// (0x2b3b90, 0x276200, 0x296c90, 0x276260). Head is in parent ticks.
namespace ClipPosition {
static int checked(qint64 tick){
    if(tick<=-INT_MAX || tick>=INT_MAX)throw std::runtime_error("Clip timing exceeds the supported time range.");
    return int(tick);
}
static ClipState at(ClipState old,int head,bool film,bool out,bool roll,int snappedEnd=0){
    qint64 end=qint64(old.start)+old.duration;
    if(head<old.start || head>=end)throw std::runtime_error("The playhead is outside the clip.");
    qint64 delta=head-(out?end:qint64(old.start));
    auto a=old;
    if(roll){
        a.offset=checked(old.offset+delta);
        if(!film)a.start=checked(old.start+delta);
    }else if(out){
        a.duration=checked(qint64(head)-old.start);
    }else{
        if(film)delta=end-snappedEnd;
        else a.start=head;
        a.duration=checked(old.duration-delta);
        a.offset=checked(old.offset+delta);
    }
    if(a.duration<=0)throw std::runtime_error("Move the playhead past the first frame of the clip.");
    checked(qint64(a.start)+a.duration);
    checked(qint64(a.offset)+a.duration);
    return a;
}
// The timeline origin is the movie start. Converting elapsed frames to
// parent time here avoids applying a root offset or scale twice.
static QByteArray sequence(const QByteArray &before,int elapsed,bool out,bool roll){
    using namespace SessionFile;
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    int film=src[0].ref("activeClip");
    int tf=film<0?-1:src[film].ref("timeFrame");
    if(tf<0 || src[tf].type!="DmeTimeFrame" || TrackOwners(src).timing[tf]!=1)
        throw std::runtime_error("The movie time frame is missing or shared.");
    auto get=[&](const char *field){
        auto a=src[tf].find(field);
        if(!a || a->kind!=7)throw std::runtime_error("Unsupported movie time frame.");
        return checked(qint64(src.number(*a)));
    };
    ClipState old{get("start"),get("duration"),get("offset"),false,false};
    if(!roll && !out)return before;
    auto a=at(old,checked(qint64(old.start)+elapsed),false,out,roll);
    if(a==old)return before;
    const double scale=src.num(tf,"scale",1);
    if(!(scale>0) || !std::isfinite(scale) || std::abs(scale*a.offset)>=INT_MAX ||
       std::abs(scale*(qint64(a.offset)+a.duration))>=INT_MAX)
        throw std::runtime_error("The movie scale would put source time outside the supported range.");
    DmxWriter writer;writer.import(src,before);
    if(a.start!=old.start)writer.setTick(src,tf,tf,"start",a.start);
    if(a.offset!=old.offset)writer.setTick(src,tf,tf,"offset",a.offset);
    if(a.duration!=old.duration)writer.setTick(src,tf,tf,"duration",a.duration);
    return writer.encode();
}
}
