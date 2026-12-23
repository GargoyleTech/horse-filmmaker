// CSFMAnimSetScriptContext::SetCurrentTime plays channels in Play and
// Record. Keep those values local to a script. The editor can be stopped
// on a different frame, and Python may exit with an exception.
namespace ScriptPlayback {
struct Value {
    DmAttributeType_t type;
    alignas(16) unsigned char before[64],last[64];
};
using Key=std::pair<DmAttributeHandle_t,int>;
static std::map<Key,Value> saved;
static int sizeOf(DmAttributeType_t type){
    const int widths[]={0,0,4,4,1,0,0,4,4,8,12,16,12,16,64};
    return type>=AT_INT && type<=AT_VMATRIX?widths[type]:0;
}
static const void *value(CDmAttribute *a,int index,DmAttributeType_t type){
    if(index<0)return a->GetType()==type?a->GetValueUntyped():nullptr;
    if(!IsArrayType(a->GetType()) || ArrayTypeToValueType(a->GetType())!=type)return nullptr;
    CDmrGenericArrayConst list(a);
    return index<list.Count()?list.GetUntyped(index):nullptr;
}
static void play(CDmeChannel *channel,int tick){
    // GetLog() can allocate a log on a previously unanimated channel.
    // A script that only samples frames must leave its graph untouched.
    if(!channel->GetValueElement<CDmeLog>("log"))return;
    auto a=channel->GetToAttribute();
    if(!a)return;
    auto type=a->GetType();
    int index=-1;
    if(IsArrayType(type)){
        index=channel->GetToArrayIndex();if(index<0)return;
        type=ArrayTypeToValueType(type);
    }
    int bytes=sizeOf(type);if(!bytes)return;
    auto original=value(a,index,type);if(!original)return;
    Key key(a->GetHandle(),index);
    auto inserted=saved.emplace(key,Value{});
    auto &v=inserted.first->second;
    // A direct field edit between clock changes supersedes the initial
    // value. Keep it when the temporary playback values are removed.
    if(inserted.second || v.type!=type || memcmp(original,v.last,bytes)){
        v.type=type;memcpy(v.before,original,bytes);
    }
    auto oldTime=channel->GetTimeState();
    channel->SetCurrentTime(DmeTime_t(tick));
    channel->Play();
    channel->SetTimeState(oldTime);
    if(auto next=value(a,index,type))memcpy(v.last,next,bytes);
}
}
void QtRestoreScriptPlayback(){
    CDisableUndoScopeGuard guard;
    for(const auto &entry:ScriptPlayback::saved){
        auto a=g_pDataModel->GetAttribute(entry.first.first);if(!a)continue;
        int index=entry.first.second;
        auto &v=entry.second;
        auto live=ScriptPlayback::value(a,index,v.type);
        if(!live || memcmp(live,v.last,ScriptPlayback::sizeOf(v.type)))continue;
        if(index<0)a->SetValue(v.type,v.before);
        else CDmrGenericArray(a).Set(index,v.type,v.before);
    }
    ScriptPlayback::saved.clear();
}

bool QtPlayScriptFrame(void *pointer,int mediaTick){
    auto shot=static_cast<CDmeFilmClip*>(pointer);
    if(!shot || !QtMotionClock::finiteTick(mediaTick))return false;
    CDisableUndoScopeGuard guard;
    std::set<CDmeChannel*> controls;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(sets[i]){
        auto &list=sets[i]->GetControls();
        for(int j=0;j<list.Count();++j)if(list[j]){
            for(auto field:{"positionChannel","orientationChannel","channel","leftvaluechannel","rightvaluechannel"})
                if(auto c=list[j]->GetValueElement<CDmeChannel>(field))controls.insert(c);
        }
    }
    // Resolve the owning channels clips within this shot. Collect and
    // validate their clocks before changing the first live value.
    std::map<CDmeChannelsClip*,int> clips;
    for(int g=0;g<shot->GetTrackGroupCount();++g){
        auto group=shot->GetTrackGroup(g);if(!group || group->GetValue<bool>("mute"))continue;
        for(int t=0;t<group->GetTrackCount();++t){
            auto track=group->GetTrack(t);if(!track || track->GetValue<bool>("mute"))continue;
            for(int k=0;k<track->GetClipCount();++k){
                auto clip=CastElement<CDmeChannelsClip>(track->GetClip(k));
                if(!clip || clip->IsMute())continue;
                for(int j=0;j<clip->m_Channels.Count();++j)if(controls.count(clip->m_Channels[j])){
                    int tick=mediaTick;
                    if(!clip->GetTimeFrame() || !QtMotionClock::convert(clip,tick,false))return false;
                    clips[clip]=tick;break;
                }
            }
        }
    }
    for(auto &entry:clips){
        auto &channels=entry.first->m_Channels;
        for(int j=0;j<channels.Count();++j)
            if(auto c=channels[j])ScriptPlayback::play(c,entry.second);
    }
    return true;
}
