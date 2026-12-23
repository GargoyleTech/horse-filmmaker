#include "movieobjects/dmetimeframe.h"
static void WriteParticleKeys(const QtLog &b,int n,const int *ticks,const float *values){
    CDisableUndoScopeGuard scope;
    CUtlVector<DmeTime_t> times;
    CUtlVector<bool> data;
    for(int i=0;i<n;++i){times.AddToTail(DmeTime_t(ticks[i]));data.AddToTail(values[i]!=0);}
    static_cast<CDmeTypedLogLayer<bool>*>(b.layer)->SetAllKeys(times,data);
}
// Identity media transform. Two ticks on each side leave room for
// both false guard keys even when the lifetime is a single sample.
void QtParticleSpan(const QtLog &log,int first,int last){
    auto clip=static_cast<CDmeChannelsClip*>(log.clip);
    CDisableUndoScopeGuard scope;
    clip->SetStartTime(DmeTime_t(first-2));
    clip->SetTimeOffset(DmeTime_t(first-2));
    clip->SetDuration(DmeTime_t(int((long long)last-first+4)));
}
static void ReadParticleKeys(const SfmMovieFrame &s,CDmeFilmClip *shot,CDmeChannelsClip *clip,CDmeChannel *ch,bool movieLevel){
    auto target=ch->GetToElement();
    if(stricmp(target->GetTypeString(),"DmeGameParticleSystem"))return;
    auto attr=ch->GetValueString("toAttribute");
    int kind=!stricmp(attr,"simulating")?0:!stricmp(attr,"emitting")?1:!stricmp(attr,"visible")?2:-1;
    if(kind<0)return;
    auto log=ch->GetValueElement<CDmeTypedLog<bool>>("log");
    auto layer=log && log->GetNumLayers()==1 && !log->IsUsingCurveTypes()?log->GetLayer(0):nullptr;
    int n=layer && !layer->IsCompressed() && ch->GetMode()==CM_PLAY?layer->GetKeyCount():0;
    std::vector<int> times(n);
    std::vector<float> values(n);
    for(int i=0;i<n;++i){times[i]=layer->GetKeyTime(i).GetTenthsOfMS();values[i]=layer->GetKeyValue(i)?1.f:0.f;}
    QtLog b={s.film,shot,clip,layer,s.fps,ToLogTime,FromLogTime,WriteParticleKeys};
    b.movieLevel=movieLevel;
    auto start=clip->ToChildMediaTime(clip->GetStartTime(),false);
    auto end=clip->ToChildMediaTime(clip->GetEndTime()-DmeTime_t(1),false);
    // Only a private, identity-timed gate clip may follow edited endpoints.
    // Never move a clip containing other bindings, or a retimed recording.
    bool own=!movieLevel && clip->m_Channels.Count()==3 && clip->GetTimeScale()==1.f &&
        clip->GetStartTime()==clip->GetTimeOffset() && clip->GetTimeFrame();
    QtParticleKeys(b,own?&clip->GetTimeFrame()->GetId():nullptr,int(shot->GetHandle()),int(target->GetHandle()),target->GetName(),target->GetValueString("particleSystemType"),
        &target->GetId(),kind,layer?&layer->GetId():nullptr,start.GetTenthsOfMS(),end.GetTenthsOfMS(),n,times.data(),values.data());
}
