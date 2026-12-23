#include "movieobjects/dmesound.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

// Enumerate variants without consuming a random slot or playing a sound.
// A null name marks a mounted loose-file root. All strings are borrowed
// only for the duration of the callback across the host/Qt CRT boundary.
void QtSoundCatalog(void *ctx,SoundCatalogSink sink){
    for(auto mount:{"GAME","PLATFORM"}){
        char paths[32768]={};
        g_pFullFileSystem->GetSearchPath(mount,false,paths,sizeof paths-1);
        sink(ctx,nullptr,paths,mount,1,100,0);
    }
    auto dll=GetModuleHandleW(L"soundemittersystem.dll");
    auto factory=dll?reinterpret_cast<CreateInterfaceFn>(GetProcAddress(dll,"CreateInterface")):nullptr;
    auto emitter=factory?static_cast<ISoundEmitterSystemBase*>(factory("VSoundEmitter003",nullptr)):nullptr;
    if(!emitter)return;
    int count=emitter->GetSoundCount();
    for(int i=0;i<count;++i){
        auto params=emitter->InternalGetParametersForSound(i);
        if(!params)continue;
        auto name=emitter->GetSoundName(i);
        if(!name || !*name)continue;
        auto script=emitter->GetSourceFileForSound(i);
        for(int j=0;j<params->NumSoundNames();++j){
            auto wave=emitter->GetWaveName(params->GetSoundNames()[j].symbol);
            if(wave && *wave)sink(ctx,name,wave,script,params->GetVolume().start,params->GetPitch().start,params->GetSoundLevel().start);
        }
    }
}

static void SetClipWaveVisible(void *ptr,bool show){
    CDisableUndoScopeGuard scope;
    if(auto c=CastElement<CDmeSoundClip>(static_cast<CDmeClip*>(ptr)))c->SetShowWave(show);
}
static void SetSoundMix(const QtClipRef &r,const SoundSettings &mix){
    CDisableUndoScopeGuard scope;
    auto c=CastElement<CDmeSoundClip>(static_cast<CDmeClip*>(r.clip));
    if(!c)return;
    c->SetFadeTimes(DmeTime_t(mix.fadeIn),DmeTime_t(mix.fadeOut));
    if(auto snd=c->GetValueElement<CDmElement>("sound"))snd->SetValue("volume",mix.gain);
}
static bool InsertSound(QtClipRef &r,const char *path,const ClipState &state,const SoundSettings &mix,const char *alias,int pitch,int level){
    CDisableUndoScopeGuard scope;
    auto track=static_cast<CDmeTrack*>(r.track);
    auto file=track->GetFileId();
    const char *label=*alias?alias:path;
    auto sound=CreateElement<CDmeGameSound>(label,file);
    auto clip=CreateElement<CDmeSoundClip>(label,file);
    if(!sound || !clip || !clip->GetTimeFrame())return false;
    sound->m_SoundName=path;sound->m_Volume=mix.gain;sound->m_Pitch=pitch;
    sound->m_GameSoundName=alias;sound->m_Level=level;
    r.pitch=pitch/100.f;r.soundLevel=level;r.soundChannel=6;r.soundStatic=true;
    sound->m_Channel=6;sound->m_IsStatic=true;
    clip->m_Sound=sound;clip->SetShowWave(true);
    r.showWave=true;r.setWaveVisible=SetClipWaveVisible;r.soundSource=sound;r.gameSound=true;
    r.clip=clip;r.clipId=&clip->GetId();r.timeId=&clip->GetTimeFrame()->GetId();
    clip->SetTimeScale(1.f);
    WriteClip(r,state);SetSoundMix(r,mix);
    track->AddClip(clip);
    return track->FindClip(clip)>=0;
}
static void RemoveSound(const QtClipRef &r){
    CDisableUndoScopeGuard scope;
    static_cast<CDmeTrack*>(r.track)->RemoveClip(static_cast<CDmeClip*>(r.clip));
}
// Game sounds live in a recording group on their shot. The timeline uses
// movie-relative ticks, but saves edits to those sounds in the shot clock.
// Use the live time frames so moving or slipping a shot moves its audio.
static CDmeFilmClip *soundMovie=nullptr;
static int ShotSoundTick(void *owner,int tick){
    auto shot=static_cast<CDmeFilmClip*>(owner);
    return shot->ToChildMediaTime(DmeTime_t(FilmTick(soundMovie,tick)),false).GetTenthsOfMS();
}
static int ShotSoundGlobal(void *owner,int tick){
    auto shot=static_cast<CDmeFilmClip*>(owner);
    return GlobalTick(soundMovie,shot->FromChildMediaTime(DmeTime_t(tick),false).GetTenthsOfMS());
}
static void BindShotSound(QtClipRef &ref,CDmeFilmClip *shot){
    if(!shot)return;
    ref.ownerShot=static_cast<CDmeClip*>(shot);
    ref.film=shot;ref.tick=ShotSoundTick;ref.global=ShotSoundGlobal;
    ref.parentScale*=shot->GetTimeScale();
}
static SoundBinding SoundTrackBinding(CDmeFilmClip *film,CDmeTrackGroup *group,CDmeTrack *track,CDmeFilmClip *shot=nullptr){
    const bool groupMuted=group->IsMute();
    const float groupGain=group->GetVolume();
    const float trackGain=track->HasAttribute("volume",AT_FLOAT)?track->GetValue<float>("volume"):1.f;
    const float volume=groupMuted?0.f:groupGain*trackGain;
    QtClipRef base={film,track,nullptr,nullptr,nullptr,&track->GetId(),FilmTick,GlobalTick,WriteClip,1.f,film->GetTimeScale(),volume,0,0};
    BindShotSound(base,shot);
    return {base,track->GetValue<bool>("mute"),[](const char *path){ReadWave(path);},InsertSound,RemoveSound,SetSoundMix,
        groupGain,trackGain,[](void *ptr,float gain,bool muted){
            CDisableUndoScopeGuard scope;
            auto track=static_cast<CDmeTrack*>(ptr);
            if(track->GetVolume()!=gain)track->SetVolume(gain);
            if(track->GetValue<bool>("mute")!=muted)track->SetMute(muted);
        },&group->GetId(),int(group->GetHandle()),int(track->GetHandle()),[](void *ptr,bool on){
            auto track=static_cast<CDmeTrack*>(ptr);
            if(on)track->SetSoloTrack();
            else CDmeTrack::SetSoloTrack(track->GetClipType(),nullptr);
        },groupGain*(shot?shot:film)->GetVolume(),groupMuted};
}
static bool AttachTrack(SoundBinding &binding,const char *groupName,const char *name){
    CDisableUndoScopeGuard scope;
    auto film=static_cast<CDmeFilmClip*>(binding.base.film);
    auto group=film->FindTrackGroup(groupName);
    bool created=!group;
    if(created)group=film->AddTrackGroup(groupName);
    if(!group)return false;
    auto track=group->AddTrack(name,DMECLIP_SOUND);
    if(!track){
        if(created)film->RemoveTrackGroup(group);
        return false;
    }
    binding=SoundTrackBinding(film,group,track);
    return true;
}
static void DetachTrack(const SoundBinding &binding,const char *groupName,bool createdGroup){
    CDisableUndoScopeGuard scope;
    auto film=static_cast<CDmeFilmClip*>(binding.base.film);
    auto group=film->FindTrackGroup(groupName);
    if(!group)return;
    group->RemoveTrack(static_cast<CDmeTrack*>(binding.base.track));
    if(createdGroup && !group->GetTrackCount())film->RemoveTrackGroup(group);
}
static void RegisterSoundEditor(CDmeFilmClip *film){
    soundMovie=film;
    auto group=film->FindTrackGroup("Sound");
    auto narration=film->FindTrackGroup("Narration");
    QtClipRef base={film,nullptr,nullptr,nullptr,nullptr,nullptr,FilmTick,GlobalTick,WriteClip,1.f,film->GetTimeScale(),1.f,0,0};
    SoundBinding draft={base,false,[](const char *path){ReadWave(path);},InsertSound,RemoveSound,SetSoundMix};
    QtTrackHost({draft,&film->GetId(),group?&group->GetId():nullptr,narration?&narration->GetId():nullptr,AttachTrack,DetachTrack});
}

// PreviewSelectedSoundClips_175800 (lines 126-146) calls TriggerTempEnt on
// every DmeGameTempEnt targeted by a selected channels clip. Queue element
// handles; the render thread fires them at the next ApplyScene, with the
// values evaluated for the current frame, then clears the queue.
static std::vector<DmElementHandle_t> previewTempEnts;
void QtPreviewTempEnts(void *const *clips,int count){
    for(int i=0;clips && i<count;++i){
        auto c=CastElement<CDmeChannelsClip>(static_cast<CDmeClip*>(clips[i]));
        if(!c)continue;
        for(int k=0;k<c->m_Channels.Count();++k){
            auto ch=c->m_Channels[k];
            auto target=ch?ch->GetToElement():nullptr;
            if(!target || stricmp(target->GetTypeString(),"DmeGameTempEnt") || !CastElement<CDmeDag>(target))continue;
            if(std::find(previewTempEnts.begin(),previewTempEnts.end(),target->GetHandle())==previewTempEnts.end())
                previewTempEnts.push_back(target->GetHandle());
        }
    }
}

// Resolve the same mounted sound selected by ReadWave, without exposing archive
// paths as ordinary files. Sound modifiers are not part of the filename.
bool QtLooseSoundPath(const char *name,char *out,int capacity){
    if(!g_pFullFileSystem || !name || !*name || !out || capacity<1)return false;
    std::string path(name);
    if(path.size()>1000 || path.find("..")!=std::string::npos || path.find(':')!=std::string::npos)return false;
    path=std::string("sound/")+PSkipSoundChars(name);
    for(auto &c:path)if(c=='\\')c='/';
    for(const char *mount:{"GAME","PLATFORM"}){
        auto f=g_pFullFileSystem->Open(path.c_str(),"rb",mount);
        if(!f)continue;
        g_pFullFileSystem->Close(f);
        PathTypeQuery_t kind=0;
        auto full=g_pFullFileSystem->RelativePathToFullPath(path.c_str(),mount,out,capacity,FILTER_NONE,&kind);
        return full && !IS_PACKFILE(kind) && *out;
    }
    return false;
}
