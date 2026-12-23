// Reconstruct the recorded emitter path without evaluating the whole movie
// at each 15 ms history step. Borrow only channels active at the destination,
// and put their values and clocks back before returning to the renderer.
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmelog.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include <set>
#include <map>
#include <unordered_set>
#include <string>
struct ParticleHistory {
    struct Binding {
        CDmeChannelsClip *clip;
        CDmeChannel *channel;
        DmeTime_t original;
    };
    std::vector<Binding> play,pass;
    std::set<int> samples;
    int step=150; // ticks: 15 ms, or longer while scrubbing
    std::map<CDmElement*,int> starts,ends;
    std::unordered_set<CDmElement*> targets;
    void add(CDmeDag *p,int start,int end){
        if(start>=end)return;
        starts[p]=start;ends[p]=end;
        targets.insert(p);
        CDmrElementArrayConst<CDmeTransform> cp(p,"controlPoints");
        std::vector<const CDmeDag*> pending{p};
        for(int i=0;i<cp.Count();++i)if(cp[i]){
            targets.insert(cp[i]);
            if(auto node=cp[i]->GetDag())pending.push_back(node->GetOverrideParent());
        }
        while(!pending.empty()){
            auto d=pending.back();pending.pop_back();
            if(!d || !targets.insert(d->GetTransform()).second)continue;
            pending.push_back(d->GetParent());
            pending.push_back(d->GetOverrideParent());
        }
    }
    void prepare(CDmeFilmClip *shot,int end){
        if(starts.empty())return;
        std::vector<Binding> active;
        for(int g=0;g<shot->GetTrackGroupCount();++g){
            auto group=shot->GetTrackGroup(g);
            if(!group || group->GetValue<bool>("mute"))continue;
            for(int i=0;i<group->GetTrackCount();++i){
                auto track=group->GetTrack(i);
                if(!track || track->GetValue<bool>("mute"))continue;
                for(int k=0;k<track->GetClipCount();++k){
                    auto clip=CastElement<CDmeChannelsClip>(track->GetClip(k));
                    if(!clip || clip->IsMute() || DmeTime_t(end)<clip->GetStartTime() || DmeTime_t(end)>=clip->GetEndTime())continue;
                    for(int j=0;j<clip->m_Channels.Count();++j){
                        CDmeChannel *ch=clip->m_Channels[j];
                        if(ch && ch->GetToElement() && (ch->GetMode()==CM_PLAY || ch->GetMode()==CM_PASS))
                            active.push_back({clip,ch,ch->GetCurrentTime()});
                    }
                }
            }
        }
        // Editor-created clips span the entire shot. Skip the potentially
        // long inactive lead-in only when a single, simple simulation log
        // has an explicit false -> true edge. Preserve the clip start for
        // layered, driven or ambiguous channels and older recordings.
        std::map<CDmElement*,Binding*> gates;
        for(auto &b:active){
            auto target=b.channel->GetToElement();
            if(!starts.count(target) || stricmp(b.channel->GetValueString("toAttribute"),"simulating"))continue;
            if(!gates.emplace(target,&b).second)gates[target]=nullptr;
        }
        std::map<int,int> ranges;
        for(auto &entry:starts){
            auto b=gates[entry.first];
            if(b && b->channel->GetMode()==CM_PLAY && b->clip->GetTimeScale()==1.f){
                auto log=b->channel->GetValueElement<CDmeTypedLog<bool>>("log");
                auto layer=log && log->GetNumLayers()==1 && !log->IsUsingCurveTypes()?log->GetLayer(0):nullptr;
                if(layer && !layer->IsCompressed() && layer->GetKeyCount()>=2 &&
                   !layer->GetKeyValue(0) && layer->GetKeyValue(1)){
                    auto onset=b->clip->FromChildMediaTime(layer->GetKeyTime(1),false);
                    int t=onset.GetTenthsOfMS();
                    if(t>entry.second && t<=ends.at(entry.first))entry.second=t;
                }
            }
            const int until=ends.at(entry.first);
            // A frozen system may be minutes behind the playhead. Only
            // evaluate the active span and its exact falling edge.
            if(entry.second<until){
                samples.insert(entry.second);
                auto r=ranges.emplace(entry.second,until);
                if(!r.second && until>r.first->second)r.first->second=until;
            }
            if(until<end)samples.insert(until);
        }
        // Share a single grid (15 ms unless scrubbing) across overlapping systems.
        long long next=LLONG_MIN;
        for(auto &span:ranges){
            if(next<span.first)next=span.first;
            for(;next<span.second;next+=step)samples.insert(int(next));
        }
        if(samples.empty())return;
        int first=*samples.begin();
        // Include upstream controls that feed an animated rescale or pack operator.
        bool changed;
        do{
            changed=false;
            for(auto &b:active)if(b.channel->GetMode()==CM_PASS && targets.count(b.channel->GetToElement()))
                if(auto from=b.channel->GetFromElement())changed|=targets.insert(from).second;
        }while(changed);
        for(auto &b:active){
            auto ch=b.channel;
            if(!targets.count(ch->GetToElement()))continue;
            if(ch->GetMode()==CM_PASS){pass.push_back(b);continue;}
            play.push_back(b);
            // Do not quantize an emission boundary to the history step.
            auto name=ch->GetValueString("toAttribute");
            if(stricmp(name,"emitting") && stricmp(name,"simulating"))continue;
            auto log=ch->GetLog();
            if(!log || log->GetNumLayers()!=1)continue;
            auto layer=log->GetLayer(0);
            if(!layer)continue;
            for(int j=0;j<layer->GetKeyCount();++j){
                auto local=layer->GetKeyTime(j);
                if(local==DMETIME_MAXTIME || local==DMETIME_MINTIME)continue;
                int tick=b.clip->FromChildMediaTime(local,false).GetTenthsOfMS();
                if(tick>first && tick<end)samples.insert(tick);
            }
        }
    }
    void evaluate(int tick,bool restore=false){
        auto position=[&](const Binding &b){
            if(!restore && DmeTime_t(tick)<b.clip->GetStartTime())return false;
            b.channel->SetCurrentTime(restore?b.original:b.clip->ToChildMediaTime(DmeTime_t(tick)));
            return true;
        };
        for(auto &b:play)if(position(b))b.channel->Play();
        for(auto &b:pass)if(position(b)){
            if(auto op=CastElement<CDmeOperator>(b.channel->GetFromElement()))op->Operate();
            b.channel->Operate();
        }
    }
};
