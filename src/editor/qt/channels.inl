#include "movieobjects/dmechannel.h"
#include "movieobjects/dmepackoperators.h"
#include "movieobjects/dmelog.h"
#include "datamodel/idatamodel.h"
#include <vector>
#include <map>
#include <set>
#include <string>
#include "movieobjects/dmecontrolgroup.h"
#include <cmath>

// A standalone shot is also the film. Cross that time frame once.
static DmeTime_t FilmToShotTime(CDmeFilmClip *film,CDmeFilmClip *shot,DmeTime_t time){
    auto local=film->ToChildMediaTime(time,false);
    return film==shot?local:shot->ToChildMediaTime(local,false);
}
static DmeTime_t ShotToFilmTime(CDmeFilmClip *film,CDmeFilmClip *shot,DmeTime_t time){
    return film->FromChildMediaTime(film==shot?time:shot->FromChildMediaTime(time,false),false);
}
static int ToLogTime(const QtLog &b,int frame){
    auto film=static_cast<CDmeFilmClip*>(b.film);
    auto shot=static_cast<CDmeFilmClip*>(b.shot);
    auto clip=static_cast<CDmeChannelsClip*>(b.clip);
    auto time=film->GetStartTime()+DmeTime_t(int(std::llround(frame*10000./b.fps)));
    auto local=film->ToChildMediaTime(time,false);
    if(!b.movieLevel)local=shot->ToChildMediaTime(local,false);
    return clip->ToChildMediaTime(local,false).GetTenthsOfMS();
}
static double FromLogTime(const QtLog &b,int tick){
    auto film=static_cast<CDmeFilmClip*>(b.film);
    auto shot=static_cast<CDmeFilmClip*>(b.shot);
    auto clip=static_cast<CDmeChannelsClip*>(b.clip);
    auto local=clip->FromChildMediaTime(DmeTime_t(tick),false);
    if(!b.movieLevel)local=shot->FromChildMediaTime(local,false);
    return (film->FromChildMediaTime(local,false)-film->GetStartTime()).GetTenthsOfMS()*b.fps/10000.;
}
#include "graph_numeric_host.inl"
#include "motion_clock_host.inl"
#include "motion_edge_host.inl"
static void WriteLog(const QtLog &b,int n,const int *ticks,const float *values){
    CDisableUndoScopeGuard scope; // the Qt undo stack owns the complete transaction
    CUtlVector<DmeTime_t> times;
    CUtlVector<float> data;
    for(int i=0;i<n;++i){times.AddToTail(DmeTime_t(ticks[i]));data.AddToTail(values[i]);}
    static_cast<CDmeTypedLogLayer<float>*>(b.layer)->SetAllKeys(times,data);
}
struct ControlInfo {
    std::string path;
    int order;
    unsigned color;
    CDmeGameModel *model;
};
using ControlPaths=std::map<CDmElement*,ControlInfo>;
static void ReadGroup(CDmeControlGroup *group,ControlPaths &groups,std::set<CDmeControlGroup*> &seen,const std::string &path,int depth,CDmeGameModel *model){
    if(!group || depth>64 || !seen.insert(group).second)return;
    const auto &controls=group->Controls();
    const auto &color=group->GroupColor();
    unsigned rgb=(color.r()<<16)|(color.g()<<8)|color.b();
    for(int i=0;i<controls.Count();++i)
        if(auto *control=controls[i])groups.emplace(control,ControlInfo{path,int(groups.size()),rgb,model});
    const auto &children=group->Children();
    for(int i=0;i<children.Count();++i){
        if(auto *child=children[i]){
            std::string sub=path;
            if(!sub.empty())sub+='\x1f';
            ReadGroup(child,groups,seen,sub+child->GetName(),depth+1,model);
        }
    }
}
static void ReadGraphBookmarks(CDmeLog *log,CDmElement *layer){
    std::vector<int> ticks;
    int counts[3]={};
    const int components=log->GetNumBookmarkComponents();
    if(components!=1 && components!=3)return;
    // A log-wide bookmark can still be owned by a lower layer after
    // removal on the editable layer. Apply only this layer's exceptions.
    const char *fields[]={"sfmGraphHiddenX","sfmGraphHiddenY","sfmGraphHiddenZ"};
    for(int c=0;c<components;++c){
        std::set<int> excluded;
        auto attr=layer->GetAttribute(fields[c]);
        if(attr && attr->GetType()==AT_TIME_ARRAY){
            CDmrArrayConst<DmeTime_t> hidden(attr);
            for(int j=0;j<hidden.Count();++j)excluded.insert(hidden[j].GetTenthsOfMS());
        }
        int total=log->GetNumBookmarks(c);
        for(int j=0;j<total;++j){
            int tick=log->GetBookmarkTime(j,c).GetTenthsOfMS();
            if(excluded.count(tick))continue;
            ++counts[c];ticks.push_back(tick);
        }
    }
    bool empty=layer->GetValue<bool>("sfmGraphKeysRemoved",false);
    if(empty || !ticks.empty())QtGraphBookmarks(&layer->GetId(),int(ticks.size()),ticks.data(),components==3?counts:nullptr,empty);
}
#include "transform_host.inl"
#include "float_host.inl"
#include "layer_flatten_host.inl"
#include "compression_host.inl"
#include "channel_graph_host.inl"
#include "log_filter_host.inl"
bool QtLensActive(const QtLog &log,int frame){return log.film && log.shot && log.clip && ActiveTransformClip(log,frame);}
#include "particle_host.inl"
static void QtChannels(const SfmMovieFrame &s,CDmeFilmClip *shot){
    if(!shot)return;
    ReadTransforms(shot);
    // Legacy camera rigs put a normalized control and its rescale operator
    // in different channels. Resolve the links after visiting all tracks.
    std::map<CDmElement*,std::vector<CDmElement*>> inputs;
    std::map<CDmElement*,std::vector<CDmeChannel*>> outputs;
    // A color pack can appear before or after its output in the clip.
    std::map<CDmElement*,std::vector<CDmeChannel*>> colorOutputs,colorDrivers;
    std::map<CDmElement*,std::vector<std::pair<CDmElement*,const char*>>> colorInputs;
    ControlPaths groups;
    std::map<CDmElement*,CDmeDag*> controlOwners;
    // A stereo control owns two distinct playback logs, even when the
    // receiving flex operators use custom names. Resolve both directions
    // of the channel links before notifying the UI of a complete pair.
    struct Pair {
        CDmElement *layers[2]={};
        bool ambiguous=false;
        void add(int side,CDmElement *layer){
            if(layers[side])ambiguous=true;
            layers[side]=layer;
        }
        void publish(int shot,const char *label)const{
            if(!ambiguous && layers[0] && layers[1])
                QtStereoControl(shot,&layers[0]->GetId(),&layers[1]->GetId(),label);
        }
    };
    struct Source {CDmElement *control;int side;};
    std::map<CDmeChannel*,Source> wired;
    std::map<CDmElement*,Pair> stereo;
    std::map<CDmeGameModel*,std::map<std::string,Pair>> legacy;
    std::map<CDmeGameModel*,std::map<std::string,int>> flexCounts;
    auto &sets=shot->GetAnimationSets();
    for(int j=0;j<sets.Count();++j){
        std::set<CDmeControlGroup*> seen;
        if(!sets[j])continue;
        ReadGroup(sets[j]->GetRootControlGroup(),groups,seen,"",0,sets[j]->GetValueElement<CDmeGameModel>("gameModel"));
        CDmeDag *dag=nullptr;
        for(auto attr:{"gameModel","light","camera","particleSystem","dag"})
            if((dag=sets[j]->GetValueElement<CDmeDag>(attr)))break;
        auto &controls=sets[j]->GetControls();
        for(int i=0;i<controls.Count();++i)if(auto control=controls[i]){
            if(dag)controlOwners.emplace(control,dag);
            for(int side=0;side<2;++side){
                auto channel=control->GetValueElement<CDmeChannel>(side?"rightvaluechannel":"leftvaluechannel");
                if(!channel)continue;
                auto entry=wired.emplace(channel,Source{control,side});
                if(!entry.second)entry.first->second.control=nullptr;
            }
        }
    }
    // Movie-level drivers still belong to the controls of their target shot.
    // Resolve ownership by object identity, never by matching clip names.
    std::set<CDmElement*> members;
    bool indexed=false;
    auto related=[&](CDmeChannel *ch){
        if(!indexed){
            indexed=true;
            std::vector<CDmeDag*> pending{shot->GetScene(false),shot->GetCamera()};
            auto addOps=[&](auto &ops){
                for(int i=0;i<ops.Count();++i)if(ops[i])members.insert(ops[i]);
            };
            addOps(shot->GetOperators());
            for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
                addOps(set->GetOperators());
                addOps(set->GetControls());
                for(auto field:{"gameModel","camera","light","particleSystem","dag"})
                    if(auto dag=set->GetValueElement<CDmeDag>(field))pending.push_back(dag);
            }
            std::set<CDmeDag*> visited;
            while(!pending.empty()){
                auto dag=pending.back();pending.pop_back();
                if(!dag || !visited.insert(dag).second)continue;
                members.insert(dag);
                if(auto t=dag->GetTransform())members.insert(t);
                if(auto model=CastElement<CDmeGameModel>(dag))
                    for(unsigned k=0;k<model->NumBones();++k)if(auto bone=model->GetBone(k))members.insert(bone);
                for(int i=0;i<dag->GetChildCount();++i)pending.push_back(dag->GetChild(i));
            }
        }
        auto target=ch->GetToElement();
        if(members.count(target) || members.count(ch->GetFromElement()) || members.count(ch) || wired.count(ch))return true;
        if(auto slave=CastElement<CDmeConstraintSlave>(target))return members.count(slave->GetTransform())!=0;
        return members.count(target->GetValueElement<CDmeGameModel>("gameModel"))!=0;
    };
    CDmeFilmClip *owners[]={shot,s.film};
    for(int ownerIndex=0;ownerIndex<(shot==s.film?1:2);++ownerIndex)
    if(auto ownerClip=owners[ownerIndex])
    for(int g=0;g<ownerClip->GetTrackGroupCount();++g){
        const bool movieLevel=ownerClip==s.film;
        auto group=ownerClip->GetTrackGroup(g);
        if(!group || group->GetValue<bool>("mute"))continue;
        for(int t=0;t<group->GetTrackCount();++t){
            auto track=group->GetTrack(t);
            if(!track || track->GetValue<bool>("mute"))continue;
            for(int i=0;i<track->GetClipCount();++i){
                auto clip=CastElement<CDmeChannelsClip>(track->GetClip(i));
                if(!clip || clip->IsMute())continue;
                for(int k=0;k<clip->m_Channels.Count();++k){
                    auto ch=clip->m_Channels[k];
                    if(!ch || !ch->GetToElement() || ch->GetMode()==CM_OFF)continue;
                    if(movieLevel && !related(ch))continue;
                    ReadParticleKeys(s,shot,clip,ch,movieLevel);
                    if(ch->GetMode()==CM_PASS && CastElement<CDmePackColorOperator>(ch->GetFromElement()) &&
                       !stricmp(ch->GetValueString("fromAttribute"),"color"))
                        colorOutputs[ch->GetFromElement()].push_back(ch);
                    if(CastElement<CDmeProjectedLight>(ch->GetToElement()) && !stricmp(ch->GetValueString("toAttribute"),"color"))
                        colorDrivers[ch->GetToElement()].push_back(ch);
                    QtDrivenField(&ch->GetToElement()->GetId(),ch->GetValueString("toAttribute"));
                    if(CastElement<CDmeProjectedLight>(ch->GetToElement())){
                        auto field=ch->GetValueString("toAttribute");
                        for(const char *k:{"visible","intensity","color","horizontalFOV","verticalFOV","castsShadows","maxDistance","minDistance"})
                            if(!stricmp(field,k))QtLightDriven(&ch->GetToElement()->GetId(),field);
                    }
                    // The log now drives a slave's base pose. Keep the
                    // control's folder on the original transform in the tree.
                    if(auto binding=CastElement<CDmeConstraintSlave>(ch->GetToElement())){
                        auto info=groups.find(ch->GetFromElement());
                        if(binding->GetTransform() && info!=groups.end() && !info->second.path.empty())
                            QtBoneGroup(&binding->GetTransform()->GetId(),info->second.path.c_str(),info->second.color);
                    }
                    if(CastElement<CDmeTransform>(ch->GetToElement()) && stricmp(ch->GetValueString("toAttribute"),"scale")){
                        const char *key=ch->GetValueString("toAttribute");
                        QtLog b={s.film,shot,clip,nullptr,s.fps,ToLogTime,FromLogTime,nullptr};
                        b.movieLevel=movieLevel;
                        auto info=groups.find(ch->GetFromElement());
                        if(info!=groups.end() && !info->second.path.empty())
                            QtBoneGroup(&ch->GetToElement()->GetId(),info->second.path.c_str(),info->second.color);
                        if(!stricmp(key,"position"))ReadTransformKeys<Vector>(ch,b,false);
                        if(!stricmp(key,"orientation"))ReadTransformKeys<Quaternion>(ch,b,true);
                        continue;
                    }
                    if(ch->GetMode()==CM_PASS && ch->GetFromElement() &&
                       !stricmp(ch->GetValueString("fromAttribute"),"result"))
                        outputs[ch->GetFromElement()].push_back(ch);
                    if(ch->GetMode()!=CM_PLAY)continue;
                    auto log=ch->GetValueElement<CDmeTypedLog<float>>("log");
                    if(!log)continue;
                    QtLog b={s.film,shot,clip,nullptr,s.fps,ToLogTime,FromLogTime,WriteLog};
                    b.movieLevel=movieLevel;
                    if(log->IsUsingCurveTypes() && !BindFloatCurve(log,b))continue;
                    auto layer=log->IsUsingCurveTypes()?static_cast<CDmeTypedLogLayer<float>*>(b.layer):EditableLayer(log,b);
                    if(!layer || layer->IsCompressed())continue;
                    auto target=ch->GetToElement();
                    if(CastElement<CDmePackColorOperator>(target))
                        colorInputs[target].push_back({layer,ch->GetValueString("toAttribute")});
                    auto model=target->GetValueElement<CDmeGameModel>("gameModel");
                    bool flex=model && !stricmp(ch->GetValueString("toAttribute"),"flexWeight");
                    auto source=ch->GetFromElement();
                    auto link=wired.find(ch);
                    auto field=ch->GetValueString("fromAttribute");
                    int side=field && !stricmp(field,"leftValue")?0:field && !stricmp(field,"rightValue")?1:-1;
                    if(link!=wired.end()){
                        auto control=link->second.control;
                        if(!control || (source && control!=source) || (side>=0 && link->second.side!=side))side=-1;
                        else{source=control;side=link->second.side;}
                    }else if(source && side>=0){
                        auto channel=source->GetValueElement<CDmeChannel>(side?"rightvaluechannel":"leftvaluechannel");
                        if(channel && channel!=ch)side=-1;
                    }
                    const char *label=flex?target->GetName():source?source->GetName():ch->GetName();
                    if(flex)++flexCounts[model][label];
                    std::string channelLabel;
                    if(source && side>=0){
                        stereo[source].add(side,layer);
                        if(!flex){
                            channelLabel=std::string(side?"right_":"left_")+label;
                            label=channelLabel.c_str();
                        }
                    }else if(flex && !source && link==wired.end()){
                        // Legacy recordings sometimes lack animation sets and
                        // source elements. Never infer a pair between two
                        // separately authored scalar controls.
                        int prefix=!strncmp(label,"left_",5)?5:!strncmp(label,"right_",6)?6:0;
                        if(prefix && label[prefix])legacy[model][label+prefix].add(prefix==6,layer);
                    }
                    const char *def=side==0?"defaultLeftValue":side==1?"defaultRightValue":"defaultValue";
                    if(source && !source->HasAttribute(def,AT_FLOAT))def="defaultValue";
                    float neutral=source && source->HasAttribute(def,AT_FLOAT)?
                        source->GetValue<float>(def):log->HasDefaultValue()?log->GetDefaultValue():0.f;
                    const bool weight=CastElement<CDmeConstraintTarget>(target) && !stricmp(ch->GetValueString("toAttribute"),"targetWeight");
                    if(weight && source && !source->HasAttribute("defaultValue",AT_FLOAT) && !log->HasDefaultValue())
                        neutral=source->GetValue<float>("value");
                    b.layer=layer;
                    int n=layer->GetKeyCount();
                    if(target->HasAttribute("expr",AT_STRING) && !stricmp(ch->GetValueString("toAttribute"),"value"))
                        inputs[target].push_back(layer);
                    if(!n && (target->HasAttribute("expr",AT_STRING) || CastElement<CDmeCamera>(target))){
                        if(log->HasDefaultValue())neutral=log->GetDefaultValue();
                        else if(source && field && source->HasAttribute(field,AT_FLOAT))
                            neutral=source->GetValue<float>(field);
                    }
                    std::vector<int> ticks(n);
                    std::vector<float> values(n);
                    for(int j=0;j<n;++j){ticks[j]=layer->GetKeyTime(j).GetTenthsOfMS();values[j]=layer->GetKeyValue(j);}
                    static_assert(sizeof(DmObjectId_t)==16);
                    if(flex)QtElementId(int(model->GetHandle()),&model->GetId());
                    QtRegisterLog(b,int(shot->GetHandle()),flex?int(model->GetHandle()):-1,clip->GetName(),label,
                                  &layer->GetId(),n,ticks.data(),values.data(),neutral);
                    if(CastElement<CDmeTransform>(target) && !stricmp(ch->GetValueString("toAttribute"),"scale"))
                        QtScaleLayer(&layer->GetId(),&target->GetId(),true);
                    auto info=groups.find(source);
                    auto owner=model?model:info!=groups.end()?info->second.model:nullptr;
                    if(owner && !flex && !strnicmp(label,"rig_",4) && !stricmp(ch->GetValueString("toAttribute"),"value"))
                        QtRigOwner(&layer->GetId(),int(owner->GetHandle()));
                    if(weight)QtChannelTarget(&layer->GetId(),nullptr,"targetWeight");
                    // Scripted controls can feed an expression or a value element
                    // in a differently named clip. Their source owns the UI row.
                    auto object=controlOwners.find(source);
                    if(object!=controlOwners.end())QtSetOwner(&layer->GetId(),&object->second->GetId());
                    ReadGraphBookmarks(log,layer);
                    if(auto camera=CastElement<CDmeCamera>(target))
                        QtChannelTarget(&layer->GetId(),&camera->GetId(),ch->GetValueString("toAttribute"));
                    if(CastElement<CDmeProjectedLight>(target)){
                        QtChannelTarget(&layer->GetId(),nullptr,ch->GetValueString("toAttribute"));
                        QtSetOwner(&layer->GetId(),&target->GetId());
                    }
                    if(auto eyeModel=CastElement<CDmeGameModel>(target)){
                        const char *field=ch->GetValueString("toAttribute");
                        if(!stricmp(field,"localViewTargetFactor") || !stricmp(field,"eyes_convergence")){
                            QtChannelTarget(&layer->GetId(),nullptr,field);
                            QtEyeOwner(&layer->GetId(),int(eyeModel->GetHandle()));
                        }
                    }
                    if(info!=groups.end())QtControlGroup(&layer->GetId(),info->second.path.c_str(),info->second.order,info->second.color);
                }
            }
        }
    }
    for(const auto &entry:colorInputs){
        auto &links=colorOutputs[entry.first];
        if(links.size()!=1)continue;
        auto light=links.front()->GetToElement();
        auto &drivers=colorDrivers[light];
        if(drivers.size()!=1 || drivers.front()!=links.front())continue;
        for(const auto &input:entry.second)
            QtLightComponent(&input.first->GetId(),&light->GetId(),input.second);
    }
    for(const auto &item:stereo)item.second.publish(int(shot->GetHandle()),item.first->GetName());
    for(const auto &owner:legacy)for(const auto &item:owner.second){
        auto &counts=flexCounts[owner.first];
        if(!counts.count(item.first) && counts["left_"+item.first]==1 && counts["right_"+item.first]==1)
            item.second.publish(int(shot->GetHandle()),item.first.c_str());
    }
    for(const auto &entry:inputs){
        auto op=entry.first;
        auto &links=outputs[op];
        if(links.size()!=1 || entry.second.size()!=1)continue;
        auto camera=CastElement<CDmeCamera>(links[0]->GetToElement());
        auto name=links[0]->GetValueString("toAttribute");
        if(CastElement<CDmeTransform>(links[0]->GetToElement()) && !stricmp(name,"scale"))
            QtScaleLayer(&entry.second[0]->GetId(),&links[0]->GetToElement()->GetId(),false);
        if(auto eyeModel=CastElement<CDmeGameModel>(links[0]->GetToElement()))
            if(!stricmp(name,"eyes_convergence") || !stricmp(name,"localViewTargetFactor"))
                QtEyeOwner(&entry.second[0]->GetId(),int(eyeModel->GetHandle()));
        // A light control can be renamed. Bind by the operator's unique
        // output, keeping the input log in its original normalized units.
        if(auto light=CastElement<CDmeProjectedLight>(links[0]->GetToElement()))
            if(!stricmp(name,"horizontalFOV") || !stricmp(name,"verticalFOV"))
                QtScaledLightCone(&entry.second[0]->GetId(),&light->GetId(),name,int(op->GetHandle()));
        if(!camera || (stricmp(name,"fieldOfView") && stricmp(name,"toneMapScale") &&
                       stricmp(name,"aperture") && stricmp(name,"focalDistance") &&
                       stricmp(name,"bloomScale") && stricmp(name,"bloomWidth") && stricmp(name,"SSAOBias") &&
                       stricmp(name,"SSAOStrength") && stricmp(name,"SSAORadius") &&
                       stricmp(name,"eyeSeparation") && stricmp(name,"zeroParallaxDistance")))continue;
        QtScaledLens(&entry.second[0]->GetId(),&camera->GetId(),name,int(op->GetHandle()));
    }
}
