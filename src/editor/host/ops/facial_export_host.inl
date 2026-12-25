#include "movieobjects/dmesound.h"

// Export only detached elements. Reject cyclic or multiply referenced clip
// graphs before asking movieobjects to build any clip stacks.
struct QtFacialExportState {
    CDmeFilmClip *movie,*shot;
    CDmElement *root;
    std::set<CDmeClip*> clips;
    int budget=100000;
    bool scan(CDmeClip *clip,int depth){
        if(!clip || depth>128 || --budget<0 || !clips.insert(clip).second)return false;
        // Picture is stored separately in subClipTrackGroup.
        for(int g=-1;g<clip->GetTrackGroupCount();++g){
            auto group=g<0?clip->GetFilmTrackGroup():clip->GetTrackGroup(g);
            if(!group || (g>=0 && group==clip->GetFilmTrackGroup()))continue;
            for(int t=0;t<group->GetTrackCount();++t){
                auto track=group->GetTrack(t);if(!track)continue;
                for(int i=0;i<track->GetClipCount();++i){auto child=track->GetClip(i);if(child && !scan(child,depth+1))return false;}
            }
        }
        return true;
    }
    bool animation(CDmeChannel *channel,const char *name){
        if(!channel)return true;
        auto log=channel->GetValueElement<CDmeLog>("log");if(!log || log->GetNumLayers()<1)return true;
        auto source=log->GetLayer(0);if(!source || source->GetKeyCount()<=0 || source->GetKeyCount()>1000000)return true;
        DmeClipStack_t stack;
        if(!channel->BuildClipStack(&stack,movie,shot))return true;
        DmeTime_t offset=stack.FromChildMediaTime(DMETIME_ZERO,false);
        double scale=(stack.FromChildMediaTime(DmeTime_t(1.0f),false)-offset).GetSeconds();
        if(!std::isfinite(scale) || scale<=0)return true;
        DmeTime_t bias=offset-shot->GetStartTime();
        auto layer=GetElement<CDmeLogLayer>(g_pDataModel->CreateElement(source->GetType(),name,DMFILEID_INVALID));
        if(!layer)return false;
        layer->SetOwnerLog(log);
        layer->CopyLayer(source);
        layer->ScaleBiasKeyTimes(scale,bias);
        DmeTime_t start=DMETIME_ZERO,end=shot->GetDuration();
        layer->InsertKeyFromLayer(start,source,(start-bias)/scale);
        layer->InsertKeyFromLayer(end,source,(end-bias)/scale);
        layer->RemoveKeysOutsideRange(start,end);
        CDmrElementArray<> animations(root,"animations");animations.AddToTail(layer);
        return true;
    }
    void sounds(CDmeClip *clip,bool recurse,int depth){
        if(!clip || depth>128)return;
        for(int g=0;g<clip->GetTrackGroupCount();++g){
            auto group=clip->GetTrackGroup(g);if(!group)continue;
            for(int t=0;t<group->GetTrackCount();++t){
                auto track=group->GetTrack(t);if(!track)continue;
                for(int i=0;i<track->GetClipCount();++i){
                    auto child=track->GetClip(i);if(!child)continue;
                    DmeClipStack_t stack;if(!child->BuildClipStack(&stack,movie,clip))continue;
                    auto start=stack.FromChildMediaTime(DMETIME_ZERO,false)-shot->GetStartTime();
                    auto end=stack.FromChildMediaTime(child->GetDuration(),false)-shot->GetStartTime();
                    if(start>=shot->GetDuration() || end<=DMETIME_ZERO)continue;
                    auto sound=CastElement<CDmeSoundClip>(child);
                    if(sound && sound->m_Sound.GetElement() && !sound->IsMute()){
                        const char *name=sound->m_Sound->m_GameSoundName;
                        if(name && *name){
                            auto event=CreateElement<CDmElement>(sound->GetName(),DMFILEID_INVALID);
                            if(event){event->SetValue("start",start);event->SetValue("end",end);event->SetValue("gamesound",name);
                                CDmrElementArray<> array(root,"sounds");array.AddToTail(event);}
                        }
                    }
                    if(recurse)sounds(child,true,depth+1);
                }
            }
        }
    }
};

bool QtFacialExport(const void *moviePtr,const void *shotGuid,const void *modelGuid,void *ctx,void (*send)(void*,const void*,int)){
    if(!g_pDataModel || !moviePtr || !shotGuid || !modelGuid || !send)return false;
    DmObjectId_t shotId,modelId;memcpy(&shotId,shotGuid,sizeof shotId);memcpy(&modelId,modelGuid,sizeof modelId);
    auto movie=const_cast<CDmeFilmClip*>(static_cast<const CDmeFilmClip*>(moviePtr));
    auto shot=GetElement<CDmeFilmClip>(g_pDataModel->FindElement(shotId));
    auto model=GetElement<CDmeGameModel>(g_pDataModel->FindElement(modelId));
    if(!shot || !model || shot->GetDuration()<=DMETIME_ZERO)return false;
    QtFacialExportState state{movie,shot,nullptr};
    if(!state.scan(movie,0) || !state.clips.count(shot))return false;
    CDmeAnimationSet *set=nullptr;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(sets[i] && sets[i]->GetValueElement<CDmeGameModel>("gameModel")==model){if(set)return false;set=sets[i];}
    if(!set)return false;
    CDisableUndoScopeGuard undo;
    auto root=CreateElement<CDmElement>(set->GetName(),DMFILEID_INVALID);if(!root)return false;
    struct Cleanup{CDmElement *root;~Cleanup(){DestroyElement(root,TD_DEEP);}} cleanup{root};
    state.root=root;root->SetValue("gamemodel",model->GetModelName());
    CDmrElementArray<> animations(root,"animations",true),sounds(root,"sounds",true);
    const auto &controls=set->GetControls();
    for(int i=0;i<controls.Count();++i){
        auto control=controls[i];if(!control || IsTransformControl(control))continue;
        if(IsStereoControl(control)){
            std::string left=std::string("left_")+control->GetName(),right=std::string("right_")+control->GetName();
            if(!state.animation(control->GetValueElement<CDmeChannel>("leftvaluechannel"),left.c_str()) ||
               !state.animation(control->GetValueElement<CDmeChannel>("rightvaluechannel"),right.c_str()))return false;
        }else if(!state.animation(control->GetValueElement<CDmeChannel>("channel"),control->GetName()))return false;
    }
    state.sounds(movie,false,0);state.sounds(shot,true,0);
    CUtlBuffer buffer(0,0,CUtlBuffer::TEXT_BUFFER);
    if(!g_pDataModel->Serialize(buffer,"keyvalues2_flat","facial_animation",root->GetHandle()) || !buffer.IsValid() || buffer.TellPut()<=0)return false;
    // The standalone movie host only registers a subset of the format
    // updaters. facial_animation shares model's version 18 update list.
    auto data=static_cast<const char*>(buffer.Base());
    int size=buffer.TellPut();
    if(!g_pDataModel->FindFormatUpdater("facial_animation")){
        auto newline=static_cast<const char*>(memchr(data,'\n',size));
        if(!newline)return false;
        const char header[]="<!-- dmx encoding keyvalues2_flat 1 format facial_animation 18 -->\n";
        send(ctx,header,int(sizeof header)-1);
        size-=int(newline+1-data);data=newline+1;
    }
    send(ctx,data,size);return true;
}
