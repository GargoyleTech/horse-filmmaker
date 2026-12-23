#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmeanimationset.h"
#include "sfmobjects/dmeprojectedlight.h"
#include <algorithm>
#include "channels.inl"
#include "aux_media_range.inl"
#include "movieobjects/dmetimeframe.h"
#include "filesystem.h"
#include "soundchars.h"
#include <set>
#include "model_host.inl"
// Defined in map_entities_host.inl, which needs the map reader in map_host.inl.
static bool QtMapModels(void *shot,const char *map,void *context,
    void (*existing)(void *,const void *,const char *,const float *),
    void (*entity)(void *,const MapModelEntity &));
#include "preset_host.inl"
#include "animation_file_host.inl"
#include "animation_ascii_host.inl"
#include "facial_export_host.inl"
#include "motion_filter_host.inl"
#include "motion_reduce_host.inl"
#include "motion_resample_host.inl"
#include "trim_log_host.inl"
#include "motion_dialog_host.inl"
#include "tier1/KeyValues.h"
#include "tfitem_host.inl"
#include "texture_host.inl"
// Keep the preview bridge independent of the retail element callback. Imported
// sessions may carry console commands and must not run them during loading.
static CDmElement *TimelineCommand(CDmeClip *clip){
    auto c=CastElement<CDmeChannelsClip>(clip);
    if(!c || c->m_Channels.Count()!=1)return nullptr;
    auto ch=c->m_Channels[0];
    auto target=ch?ch->GetToElement():nullptr;
    if(!target || stricmp(target->GetTypeString(),"DmeGameCommand") ||
       stricmp(ch->GetValueString("toAttribute"),"active") || !target->HasAttribute("command",AT_STRING))return nullptr;
    return target;
}
static bool TimelineCommandActive(const QtClipRef &ref,int tick,const char *approved){
    auto track=static_cast<CDmeTrack*>(ref.track);
    auto group=static_cast<CDmeTrackGroup*>(ref.triggerGroup);
    auto clip=static_cast<CDmeClip*>(ref.clip);
    if(track->IsMute() || group->GetValue<bool>("mute") || clip->GetValue<bool>("mute"))return false;
    auto target=TimelineCommand(clip);
    if(!target || strcmp(target->GetValueString("command"),approved))return false;
    auto ch=CastElement<CDmeChannelsClip>(clip)->m_Channels[0];
    auto log=ch->GetValueElement<CDmeTypedLog<bool>>("log");
    const DmeTime_t local(tick);
    // SetCurrentTime clamps to the clip ends in retail. Holding the final
    // value catches forward seeks that skip the entire two-frame clip.
    return ch->GetMode()==CM_PLAY && log && clip->GetDuration()>DmeTime_t(0)
        && log->GetValue(clip->ToChildMediaTime(local,true));
}
static void AnimationGroupRules(KeyValues *node,std::string path,int depth){
    if(depth>32)return;
    auto rgba=[](Color c){return (unsigned(c.a())<<24)|(unsigned(c.r())<<16)|(unsigned(c.g())<<8)|unsigned(c.b());};
    auto group=rgba(node->GetColor("groupColor",Color(0,128,255,255)));
    auto control=rgba(node->GetColor("controlColor",Color(200,200,200,255)));
    unsigned color=group&0xffffff;
    QtAnimationGroupStyle(path.c_str(),group,control,
        int(node->GetBool("visible",true))|(node->GetBool("selectable",true)<<1)|(node->GetBool("snap",true)<<2));
    QtAnimationGroup(nullptr,path.c_str(),color);
    for(auto entry=node->GetFirstSubKey();entry;entry=entry->GetNextKey()){
        if(entry->GetDataType()==KeyValues::TYPE_NONE){
            AnimationGroupRules(entry,path+(path.empty()?"":"\x1f")+entry->GetName(),depth+1);
        }else if(!stricmp(entry->GetName(),"control"))QtAnimationGroup(entry->GetString(),path.c_str(),color);
    }
}
static void AnimationGroups(){
    QtAnimationGroup(nullptr,nullptr,0);
    KeyValues *rules=new KeyValues("groupFile");
    const char *file="cfg/sfm_defaultanimationgroups.txt";
    // SFM tool config: the mod's own override, then SFM's platform copy, then GAME. Mounted
    // game folders can carry stale copies (Steam HL2 ships a flat, face-only one from an old
    // SFM) that must not replace SFM's hierarchical groups.
    if(rules->LoadFromFile(g_pFullFileSystem,file,"MOD") || rules->LoadFromFile(g_pFullFileSystem,file,"PLATFORM") ||
       rules->LoadFromFile(g_pFullFileSystem,file,"GAME"))
        AnimationGroupRules(rules,"",0);
    rules->deleteThis();
}
#include "particle_create_host.inl"
#include "bookmark_host.inl"

static int FilmTick(void *film,int tick){
    auto f=static_cast<CDmeFilmClip*>(film);
    return f->ToChildMediaTime(f->GetStartTime()+DmeTime_t(tick),false).GetTenthsOfMS();
}
static int GlobalTick(void *film,int tick){
    auto f=static_cast<CDmeFilmClip*>(film);
    return (f->FromChildMediaTime(DmeTime_t(tick),false)-f->GetStartTime()).GetTenthsOfMS();
}
static void WriteClip(const QtClipRef &r,const ClipState &state){
    CDisableUndoScopeGuard scope;
    auto clip=static_cast<CDmeClip*>(r.clip);
    auto track=static_cast<CDmeTrack*>(r.track);
    clip->SetStartTime(DmeTime_t(state.start));
    clip->SetDuration(DmeTime_t(state.duration));
    clip->SetTimeOffset(DmeTime_t(state.offset));
    clip->SetMute(state.muted);
    if(track->GetValue<bool>("mute")!=state.trackMuted)track->SetMute(state.trackMuted);
}
static void ReadWave(const std::string &name){
    if(name.empty())return;
    if(name.size()>1000 || name.find("..")!=std::string::npos || name.find(':')!=std::string::npos){
        QtAudioReadWarning(name.c_str(),"invalid mounted sound path");
        return;
    }
    // The DMX identity retains Source's sound modifiers. They are not
    // part of the mounted file name.
    std::string path=std::string("sound/")+PSkipSoundChars(name.c_str());
    for(auto &c:path)if(c=='\\')c='/';
    for(const char *mount:{"GAME","PLATFORM"}){
        auto f=g_pFullFileSystem->Open(path.c_str(),"rb",mount);
        if(!f)continue;
        unsigned size=g_pFullFileSystem->Size(f);
        if(size && size<=128u*1024*1024){
            std::vector<char> buffer(size);
            const int read=g_pFullFileSystem->Read(buffer.data(),size,f);
            if(read==int(size))QtWave(name.c_str(),buffer.data(),int(size));
            else{
                char error[192];sprintf_s(error,"short read on %s mount (%d of %u bytes)",mount,read,size);
                QtAudioReadWarning(path.c_str(),error);
            }
        }else{
            char error[192];sprintf_s(error,"invalid source size on %s mount (%u bytes, maximum 128 MiB)",mount,size);
            QtAudioReadWarning(path.c_str(),error);
        }
        g_pFullFileSystem->Close(f);return;
    }
    QtAudioReadWarning(path.c_str(),"asset missing from GAME and PLATFORM mounts");
}

#include "sound_host.inl"
#include "icvar.h"
#include "tier1/convar.h"
// CMovieDoc::ResolveRenderSettings (moviedoc.cpp:1436-1471), run on session
// load (a frame-rate change reopens the session here too) and when the render
// settings' lightAverage or modelLod is written, added or removed
// (element_host.inl AccessField and ChangeSchema).
// Engine defaults are r_lod -1, r_lightaverage 1 and r_portalsopenall 0.
// Retail also sets mat_motion_blur_strength 6.66666 and mat_motion_blur_percent_of_screen_max
// 100 here, for a movie blur that no renderer uses (capture.inl accumulates samples instead).
// They only spoiled the blur of Game Mode, so the game keeps its own values.
static void ResolveRenderSettings(CDmElement *render){
    if(!render || !g_pCVar)return;
    if(auto cv=g_pCVar->FindVar("r_portalsopenall"))cv->SetValue(1);
    if(auto cv=g_pCVar->FindVar("r_lightaverage"))cv->SetValue(render->GetValue<int>("lightAverage",0));
    if(auto cv=g_pCVar->FindVar("r_lod"))cv->SetValue(render->GetValue<int>("modelLod",0));
}
#include "element_host.inl"
#include "element_link_host.inl"
#include "element_referrers.inl"
#include "script_elements.inl"
#include "script_pose_host.inl"
#include "script_rig_host.inl"
#include "script_scene_host.inl"
#include "script_rig_sample.inl"
#include "audio_listener_host.inl"
#include "script_bake_host.inl"
#include "script_clock_host.inl"
#include "script_playback_host.inl"
#include "script_motion_host.inl"
#include "generate_samples_host.inl"
#include "script_attachment_host.inl"
#include "script_ik_host.inl"
static CDmElement *RenderSettings(CDmElement *root);
static CDmElement *ProgressiveSettings(CDmElement *root);
// Retail Unk_28bd80 (CMovieDoc::ReloadFromDatabase +0x1bb): the clip's
// "particleFiles", those of its animation sets, then every film track clip.
// The client catalog (QtStartupParticles) does the read and precache.
static void StartupParticleFiles(CDmeFilmClip *clip,std::set<const void*> &seen,std::set<std::string> &files){
    if(!clip || !seen.insert(clip).second)return;
    auto read=[&](const CDmElement *owner){
        CDmrStringArrayConst list(owner,"particleFiles");
        for(int i=0,n=list.IsValid()?list.Count():0;i<n;++i){
            const char *file=list[i];
            if(file && *file && files.insert(file).second && !QtStartupParticles(file))
                Warning("[SFM particles] Could not load startup particle file '%s'\n",file);
        }
    };
    read(clip);
    CAnimSetGroupAnimSetTraversal traversal(clip);
    while(CDmeAnimationSet *set=traversal.Next())read(set);
    auto track=clip->GetFilmTrack();
    for(int i=0,n=track?track->GetClipCount():0;i<n;++i)
        StartupParticleFiles(CastElement<CDmeFilmClip>(track->GetClip(i)),seen,files);
}
static void QtSession(const SfmMovieFrame &s,const char *path,const char *map){
    ResetOverlaySurfaces();
    QtStart(s.film,path,map,s.frameCount,s.fps,s.frame);
    ReadMotionDefaults(s.root);
    rigHandles.clear();AnimationGroups();
    QtBindFields(AccessField,ChangeSchema);
    auto refinementSettings=ProgressiveSettings(s.root);
    auto render=RenderSettings(s.root);
    QtProgressiveSettings(refinementSettings?int(refinementSettings->GetHandle()):-1,render?int(render->GetHandle()):-1);
    ResolveRenderSettings(render);
    char paths[32768]={};
    g_pFullFileSystem->GetSearchPath("GAME",false,paths,sizeof paths-1);
    QtScriptPaths(paths);
    char modPath[4096]={};
    g_pFullFileSystem->GetSearchPath("MOD",false,modPath,sizeof modPath-1);
    QtNarrationPath(modPath);
    auto *film=s.film;
    {
        std::set<const void*> seen;std::set<std::string> files;
        StartupParticleFiles(film,seen,files);
    }
    auto *shots=film->GetFilmTrack();
    ReadBookmarks(film,film);
    RegisterSoundEditor(film);
    std::set<std::string> waves;
    auto add=[&](int lane,CDmeTrack *track,CDmeClip *clip,CDmeTrackGroup *group,CDmeFilmClip *shot){
        auto tf=clip->GetTimeFrame();
        if(!tf)return;
        ClipState state={clip->GetStartTime().GetTenthsOfMS(),clip->GetDuration().GetTenthsOfMS(),
            clip->GetTimeOffset().GetTenthsOfMS(),clip->IsMute(),track->GetValue<bool>("mute")};
        QtClipRef ref={film,track,clip,&clip->GetId(),&tf->GetId(),&track->GetId(),
            FilmTick,GlobalTick,WriteClip,clip->GetTimeScale(),film->GetTimeScale(),1.f,0,0};
        const char *wave="",*alias="";
        if(lane){
            BindShotSound(ref,shot);
            ref.showWave=clip->GetValue<bool>("showwave");
            ref.setWaveVisible=SetClipWaveVisible;
            if(auto sound=clip->GetValueElement<CDmElement>("sound")){
                ref.soundSource=sound;
                wave=sound->GetValueString("soundname");
                if(!wave || !wave[0])wave=sound->GetName();
                if(wave && waves.insert(wave).second)ReadWave(wave);
                int pitch=sound->GetValue<int>("pitch");
                if(pitch>0 && pitch<=255)ref.pitch=pitch/100.f;
                ref.looping=sound->GetValue<bool>("looping");
                if(sound->HasAttribute("volume",AT_FLOAT))ref.volume=ref.sourceGain=sound->GetValue<float>("volume");
                if(sound->IsA("DmeGameSound")){
                    ref.gameSound=true;
                    alias=sound->GetValueString("gameSoundName");
                    ref.soundStatic=sound->GetValue<bool>("static");
                    ref.soundLevel=sound->GetValue<int>("level");
                    ref.soundChannel=sound->GetValue<int>("channel");
                    ref.soundFlags=sound->GetValue<int>("flags");
                    if(sound->HasAttribute("origin",AT_VECTOR3)){
                        Vector origin=sound->GetValue<Vector>("origin");
                        ref.soundOrigin[0]=origin.x;ref.soundOrigin[1]=origin.y;ref.soundOrigin[2]=origin.z;
                    }
                    if(sound->HasAttribute("direction",AT_VECTOR3)){
                        Vector direction=sound->GetValue<Vector>("direction");
                        ref.soundDirection[0]=direction.x;ref.soundDirection[1]=direction.y;ref.soundDirection[2]=direction.z;
                    }
                }
            }
            if(group->GetValue<bool>("mute"))ref.volume=0;
            if(track->HasAttribute("volume",AT_FLOAT))ref.volume*=track->GetValue<float>("volume");
            if(group->HasAttribute("volume",AT_FLOAT))ref.volume*=group->GetValue<float>("volume");
            ref.fadeIn=clip->GetValue<DmeTime_t>("fadeIn").GetTenthsOfMS();
            ref.fadeOut=clip->GetValue<DmeTime_t>("fadeOut").GetTenthsOfMS();
        }
        QtClip(lane,track->GetName(),clip->GetName(),ref,state,wave,alias);
    };
    for(int i=0;shots && i<shots->GetClipCount();++i) if(auto *c=shots->GetClip(i)){
        QtElementId(int(c->GetHandle()),&c->GetId());
        add(0,shots,c,nullptr,nullptr);
        auto shot=CastElement<CDmeFilmClip>(c);
        // The callbacks resolve GetScene(false) at edit time. A shot can acquire
        // its first scene later through camera creation or adjustment restore.
        if(shot)QtModelHost(&c->GetId(),ModelHost{shot,ApplyParticle,ScaleParticle,QtReadModel,QtApplyModel,ApplyLightProperties,QtMapModels},paths);
        ReadBookmarks(film,shot);
        QtChannels(s,shot);
        if(shot)for(int j=0;j<shot->GetTrackGroupCount();++j)
            if(auto tracks=shot->GetTrackGroup(j))QtRecordGroup(int(shot->GetHandle()),tracks->GetName());
    }
    if(!shots){
        QtElementId(int(film->GetHandle()),&film->GetId());
        QtModelHost(&film->GetId(),ModelHost{film,ApplyParticle,ScaleParticle,QtReadModel,QtApplyModel,ApplyLightProperties,QtMapModels},paths);
        QtChannels(s,film);
        for(int j=0;j<film->GetTrackGroupCount();++j)
            if(auto tracks=film->GetTrackGroup(j))QtRecordGroup(int(film->GetHandle()),tracks->GetName());
    }
    if(auto picture=film->GetFilmTrackGroup())
        QtTimelineGroup(&film->GetId(),&picture->GetId(),int(picture->GetHandle()),picture->GetName(),nullptr,picture->GetTrackCount(),true,picture->IsMute(),picture->IsVisible());
    int lane=1;
    CDmeTrack::SetSoloTrack(DMECLIP_CHANNEL,nullptr);
    CDmeTrack::SetSoloTrack(DMECLIP_FX,nullptr);
    auto readTimeline=[&](CDmeFilmClip *parent){
        if(auto fx=parent->GetValueElement<CDmElement>("materialOverlay"))
            QtFilmOverlay(&parent->GetId(),&fx->GetId());
        auto shot=parent==film?nullptr:parent;
        for(int g=0;g<parent->GetTrackGroupCount();++g){
            auto *group=parent->GetTrackGroup(g);
            if(!group || group==parent->GetFilmTrackGroup())continue;
            bool listed=!group->GetTrackCount();
            if(listed)QtTimelineGroup(&parent->GetId(),&group->GetId(),int(group->GetHandle()),group->GetName(),shot?shot->GetName():nullptr,0,false,false,group->IsVisible());
            for(int j=0;j<group->GetTrackCount();++j){
                auto *tr=group->GetTrack(j);
                if(!tr || tr==shots)continue;
                auto kind=tr->GetClipType();
                if(kind!=DMECLIP_SOUND && kind!=DMECLIP_CHANNEL && kind!=DMECLIP_FX)continue;
                if(!listed){
                    QtTimelineGroup(&parent->GetId(),&group->GetId(),int(group->GetHandle()),group->GetName(),
                                    shot?shot->GetName():nullptr,group->GetTrackCount(),false,false,group->IsVisible());
                    listed=true;
                }
                auto binding=SoundTrackBinding(film,group,tr,shot);
                QtTimelineTrack(lane,tr->GetName(),group->GetName(),binding,tr->IsSynched(),tr->IsCollapsed(),kind);
                for(int i=0;i<tr->GetClipCount();++i){
                    auto *c=tr->GetClip(i);
                    if(!c)continue;
                    if(kind==DMECLIP_SOUND){
                        if(c->GetClipType()==DMECLIP_SOUND)add(lane,tr,c,group,shot);
                        continue;
                    }
                    auto tf=c->GetTimeFrame();if(!tf)continue;
                    auto ref=binding.base;
                    ref.clip=c;ref.clipId=&c->GetId();ref.timeId=&tf->GetId();ref.scale=c->GetTimeScale();
                    ClipState state={c->GetStartTime().GetTenthsOfMS(),c->GetDuration().GetTenthsOfMS(),
                        c->GetTimeOffset().GetTenthsOfMS(),c->GetValue<bool>("mute"),binding.muted};
                    ref.mediaRange=AuxMediaRange;
                    auto target=kind==DMECLIP_CHANNEL?TimelineCommand(c):nullptr;
                    if(target){ref.triggerGroup=group;ref.triggerAt=TimelineCommandActive;}
                    QtTimelineElement(lane,c->GetName(),c->GetTypeString(),int(c->GetHandle()),ref,state,
                        target?&target->GetId():nullptr,target?target->GetValueString("command"):nullptr);
                }
                ++lane;
            }
        }
    };
    readTimeline(film);
    for(int i=0;shots && i<shots->GetClipCount();++i)
        if(auto shot=CastElement<CDmeFilmClip>(shots->GetClip(i)))readTimeline(shot);
    QtClipsReady();
}
#include "gizmo_host.inl"
static void QtUpdate(const SfmMovieFrame &s,bool exporting){
    QtInspect(InspectElement,int(s.root->GetHandle()),int(s.film->GetHandle()),s.camera?int(s.camera->GetHandle()):-1);
    QtScene(s.film->GetName(),s.shotTicks,s.shot?int(s.shot->GetHandle()):-1,s.shot?s.shot->GetName():"",
        s.camera?s.camera->GetName():"",s.camera?s.camera->GetFOVx():0,s.camera?s.camera->GetToneMapScale():0);
    CameraPose pose={};
    if(s.camera){
        matrix3x4_t view;
        Vector p;QAngle a;
        s.camera->GetAbsTransform(view);MatrixAngles(view,a,p);
        pose={p.x,p.y,p.z,a.x,a.y,a.z,s.camera->GetFOVx(),s.camera->GetFocalDistance()};
    }
    QtCameraPose(pose);
    PublishDag(s.camera,3);
    if(s.shot)for(auto handle:rigHandles[s.shot])if(handle->IsVisible())PublishDag(handle,6);
    for(int i=0;i<s.lightCount;++i)PublishDag(s.lights[i],2);
    if(s.shot){
        auto &sets=s.shot->GetAnimationSets();
        for(int i=0;i<sets.Count();++i){
            auto *a=sets[i];if(!a)continue;
            auto *model=a->GetValueElement<CDmeGameModel>("gameModel");
            if(model)QtElementId(int(model->GetHandle()),&model->GetId());
            if(a->GetValueElement<CDmeDag>("particleSystem"))continue;
            CDmeDag *other=a->GetValueElement<CDmeDag>("light");
            if(!other){
                other=a->GetValueElement<CDmeDag>("camera");
                if(other && other!=s.camera)PublishDag(other,3);
            }
            if(!other && !model){
                other=a->GetValueElement<CDmeDag>("dag");
                if(other)QtElementId(int(other->GetHandle()),&other->GetId());
            }
            QtItem(0,model?int(model->GetHandle()):-1,a->GetName(),a->GetTypeString(),model?model->GetModelName():"",
                other?int(other->GetHandle()):-1,&a->GetId());
        }
        for(int i=0;i<s.modelCount;++i){
            auto *model=s.models[i];int id=int(model->GetHandle());
            QtElementId(id,&model->GetId());
            QtItem(1,id,model->GetName(),model->GetTypeString(),model->GetModelName());
            for(int k=0;k<model->NumGlobalFlexControllers();++k){
                auto *op=model->GetGlobalFlexController(k);
                if(op)QtFlex(id,op->GetName(),op->m_flexWeight);
            }
        }
        for(int i=0;i<s.lightCount;++i)QtItem(2,-1,s.lights[i]->GetName(),s.lights[i]->GetTypeString(),"");
        for(int i=0;i<s.particleCount;++i){
            auto p=s.particles[i];
            PublishDag(p,4);
            for(int j=0;j<p->GetChildCount();++j)PublishDag(p->GetChild(j),4);
            QtItem(3,int(p->GetHandle()),p->GetName(),p->GetTypeString(),p->GetValueString("particleSystemType"));
        }
    }
    // Keep shot IDs, lens, visibility and pose data current for the movie.
    // Rebuild the inspector/tree and graph tangents on the next editor frame.
    if(!exporting)QtEndScene();
}
