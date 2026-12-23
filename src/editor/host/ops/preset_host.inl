// Preset controls predate the split into separate left/right attributes.
// Read the raw fields with the native DMX serializer and resolve balance in
// the editor, where the neutral value for each model controller is known.
#include "tier1/utlbuffer.h"
class FacePresetFormat final : public IDmFormatUpdater {
public:
    const char *GetName()const override{return "sfm_face_values";}
    const char *GetDescription()const override{return "Facial control values";}
    const char *GetExtension()const override{return "pre";}
    const char *GetDefaultEncoding()const override{return "keyvalues2";}
    int GetCurrentVersion()const override{return 1;}
    bool Update(CDmElement **root,int version)override{return version==1 && root && CastElement<CDmePresetGroup>(*root);}
};
static bool StaticPresetGroup(CDmePresetGroup *group,bool allowHidden=false){
    return group && (allowHidden || group->GetValue<bool>("visible",true)) && stricmp(group->GetName(),"procedural");
}
static bool NonProceduralPreset(CDmePreset *p){
    return p &&
        !(p->HasAttribute("procedural",AT_INT) && p->GetValue<int>("procedural")) &&
        !(p->HasAttribute("procedural",AT_BOOL) && p->GetValue<bool>("procedural"));
}
static bool LocalPreset(CDmePreset *p){
    return NonProceduralPreset(p) && (!p->HasAttribute("anchor") ||
        (p->HasAttribute("anchor",AT_ELEMENT) && p->GetValue<DmElementHandle_t>("anchor")==DMELEMENT_HANDLE_INVALID));
}
static bool StaticPreset(CDmePreset *p){
    return LocalPreset(p) && !p->GetValue<bool>("animated",false);
}
static void ReadFaceValues(CDmePresetGroup *group,void *ctx,QtFaceValue send){
    auto &presets=group->GetPresets();
    for(int i=0;i<presets.Count();++i)if(auto p=presets[i]){
        if(!StaticPreset(p))continue;
        auto &values=p->GetControlValues();
        for(int j=0;j<values.Count();++j)if(auto item=values[j]){
            const char *fields[]={"value","leftValue","rightValue","balance","multilevel"};
            float data[5]={0,0,0,.5f,.5f};int present=0;
            for(int k=0;k<5;++k)if(item->HasAttribute(fields[k],AT_FLOAT)){
                data[k]=item->GetValue<float>(fields[k]);present|=1<<k;
            }
            if(present&23)send(ctx,group->GetName(),p->GetName(),item->GetName(),present,data);
        }
    }
}
static void ReadFaceGroup(CDmePresetGroup *group,void *ctx,QtFaceValue send){
    if(StaticPresetGroup(group))ReadFaceValues(group,ctx,send);
}
template<class Receive> static void ParsePresetGroup(const char *text,int size,Receive receive){
    CDisableUndoScopeGuard scope;
    // Both callers supply a trailing NUL outside the file size.
    if(!text || size<=0 || size>16*1024*1024)return;
    const char *body=strstr(text,"-->");
    if(!body || body-text>200)return;
    char kind[32]={};int encoding=0,version=0;
    const bool binary=!strncmp(text,"<!-- dmx encoding binary ",25);
    const char *pattern=binary?"<!-- dmx encoding binary %d format %31s %d":"<!-- dmx encoding keyvalues2 %d format %31s %d";
    if(sscanf_s(text,pattern,&encoding,kind,unsigned(sizeof kind),&version)!=3 ||
        encoding!=(binary?5:1) || version<1 || (stricmp(kind,"preset") && stricmp(kind,"model") && stricmp(kind,"movieobjects")))return;
    // Use a private format for the raw group only. This keeps the session
    // format updater and any model format updaters completely independent.
    static FacePresetFormat format;
    if(!g_pDataModel->FindFormatUpdater(format.GetName()))g_pDataModel->AddFormatUpdater(&format);
    CUtlBuffer buf(0,0,binary?0:CUtlBuffer::TEXT_BUFFER);
    if(binary){
        if(!QtValidPresetBinary(text,size))return;
        const int offset=int(strlen(text))+1;
        buf.PutString("<!-- dmx encoding binary 5 format sfm_face_values 1 -->\n");
        buf.Put(text+offset,size-offset);
    }else{
        if(memchr(text,0,size))return;
        buf.PutString("<!-- dmx encoding keyvalues2 1 format sfm_face_values 1 -->");buf.PutString(body+3);
    }
    const char *scratch="__sfm_qt_facial_controls.pre";
    if(g_pDataModel->GetFileId(scratch)!=DMFILEID_INVALID)return;
    DmElementHandle_t h=DMELEMENT_HANDLE_INVALID;
    bool ok=g_pDataModel->Unserialize(buf,binary?"binary":"keyvalues2",nullptr,nullptr,scratch,CR_FORCE_COPY,h);
    auto root=ok?GetElement<CDmElement>(h):nullptr;
    auto file=root?root->GetFileId():g_pDataModel->GetFileId(scratch);
    if(auto group=CastElement<CDmePresetGroup>(root))receive(group);
    if(file!=DMFILEID_INVALID)g_pDataModel->RemoveFileId(file);
}
namespace StaticTransformPresets {
// Name lookup is scoped to a set. A repeated name cannot safely choose one
// of two controls, groups or values; do not use the first match.
struct Less {
    bool operator()(const char *a,const char *b)const{return stricmp(a,b)<0;}
};
template<class Array> static std::set<const char*,Less> duplicates(const Array &list){
    std::set<const char*,Less> seen,result;
    for(int i=0;i<list.Count();++i)if(auto item=list[i])
        if(!seen.insert(item->GetName()).second)result.insert(item->GetName());
    return result;
}
template<class T> static bool editable(CDmeChannel *ch){
    auto log=ch->GetValueElement<CDmeTypedLog<T>>("log");
    QtLog binding={};auto layer=EditableLayer(log,binding);
    const CUtlBinaryBlock *packed=nullptr;
    return TransformEncoding(layer,packed);
}
struct Links {
    std::map<CDmElement*,int> owners;
    std::map<CDmElement*,CDmeAnimationSet*> targets;
    std::map<CDmElement*,CDmeChannel*> input[2];
    explicit Links(CDmeFilmClip *shot){
        auto &sets=shot->GetAnimationSets();
        for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
            auto &controls=set->GetControls();
            for(int j=0;j<controls.Count();++j)if(auto c=controls[j]){
                ++owners[c];
                for(auto key:{"positionChannel","orientationChannel"})
                    if(auto ch=c->GetValueElement<CDmeChannel>(key))if(auto target=ch->GetToElement()){
                        auto r=targets.emplace(target,set);
                        if(!r.second && r.first->second!=set)r.first->second=nullptr;
                    }
            }
        }
        // Use the same unmuted channels as ReadTransformKeys. Competing
        // writers, including those from other sets, invalidate that axis.
        for(int g=0;g<shot->GetTrackGroupCount();++g){
            auto group=shot->GetTrackGroup(g);
            if(!group || group->GetValue<bool>("mute"))continue;
            for(int t=0;t<group->GetTrackCount();++t){
                auto track=group->GetTrack(t);
                if(!track || track->GetValue<bool>("mute"))continue;
                for(int i=0;i<track->GetClipCount();++i){
                    auto clip=CastElement<CDmeChannelsClip>(track->GetClip(i));
                    if(!clip || clip->IsMute())continue;
                    for(int j=0;j<clip->m_Channels.Count();++j){
                        auto ch=clip->m_Channels[j];
                        if(!ch || ch->GetMode()==CM_OFF)continue;
                        auto target=CastElement<CDmeTransform>(ch->GetToElement());
                        if(!target)continue;
                        const char *field=ch->GetValueString("toAttribute");
                        int axis=!stricmp(field,"position")?0:!stricmp(field,"orientation")?1:-1;
                        if(axis<0)continue;
                        auto r=input[axis].emplace(target,ch);
                        if(!r.second)r.first->second=nullptr;
                    }
                }
            }
        }
    }
    template<class Receive> void bindings(CDmElement *control,Receive receive){
        if(owners[control]!=1 || stricmp(control->GetTypeString(),"DmeTransformControl"))return;
        CDmeChannel *channels[]={control->GetValueElement<CDmeChannel>("positionChannel"),
                                 control->GetValueElement<CDmeChannel>("orientationChannel")};
        if(channels[0] && channels[1] && channels[0]->GetToElement()!=channels[1]->GetToElement())return;
        for(int axis=0;axis<2;++axis){
            auto ch=channels[axis];
            const char *key=axis?"valueOrientation":"valuePosition";
            if(!ch || ch->GetMode()!=CM_PLAY || ch->GetFromElement()!=control ||
               stricmp(ch->GetValueString("fromAttribute"),key))continue;
            auto target=ch->GetToElement();
            auto found=input[axis].find(target);
            if(found==input[axis].end() || found->second!=ch || !targets[target])continue;
            if(axis?!editable<Quaternion>(ch):!editable<Vector>(ch))continue;
            receive(target,axis!=0);
        }
    }
};
static bool readValue(CDmElement *item,bool rotation,float *data){
    const char *key=rotation?"valueOrientation":"valuePosition";
    if(!item->HasAttribute(key,rotation?AT_QUATERNION:AT_VECTOR3))return false;
    if(rotation){
        auto q=item->GetValue<Quaternion>(key);
        float length=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
        if(!IsFinite(length) || length<1.e-10f)return false;
        // Preserve already-unit components across repeated text round trips.
        float scale=fabsf(length-1.f)<1.e-6f?1.f:1.f/sqrtf(length);
        data[0]=q.x*scale;data[1]=q.y*scale;data[2]=q.z*scale;data[3]=q.w*scale;
    }else{
        auto p=item->GetValue<Vector>(key);
        if(!p.IsValid())return false;
        data[0]=p.x;data[1]=p.y;data[2]=p.z;
    }
    return true;
}
using Names=std::map<const char*,CDmElement*,Less>;
static Names namesFor(CDmeAnimationSet *set){
    Names byName;
    auto &controls=set->GetControls();
    for(int i=0;i<controls.Count();++i)if(auto c=controls[i]){
        if(!*c->GetName())continue;
        auto entry=byName.emplace(c->GetName(),c);
        if(!entry.second)entry.first->second=nullptr;
    }
    return byName;
}
static CDmeAnimationSet *modelSet(CDmeFilmClip *shot,int model){
    if(!shot || model==-1)return nullptr;
    CDmeAnimationSet *result=nullptr;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
        auto game=set->GetValueElement<CDmeGameModel>("gameModel");
        if(!game || int(game->GetHandle())!=model)continue;
        if(result)return nullptr;
        result=set;
    }
    return result;
}
template<class Receive> static void readGroup(CDmePresetGroup *group,Receive receive,bool allowHidden=false){
    if(!StaticPresetGroup(group,allowHidden))return;
    auto &poses=group->GetPresets();
    auto repeatedPoses=duplicates(poses);
    for(int j=0;j<poses.Count();++j){
        auto pose=poses[j];
        if(!StaticPreset(pose) || repeatedPoses.count(pose->GetName()))continue;
        auto &values=pose->GetControlValues();
        auto repeatedValues=duplicates(values);
        for(int k=0;k<values.Count();++k)if(auto item=values[k]){
            if(!*item->GetName() || repeatedValues.count(item->GetName()))continue;
            receive(group->GetName(),pose->GetName(),item);
        }
    }
}
}
void QtReadTransformBindings(void *ptr,int model,void *ctx,QtTransformBinding send){
    using namespace StaticTransformPresets;
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    auto set=modelSet(shot,model);
    if(!set || !send)return;
    Links links(shot);
    for(auto entry:namesFor(set))if(entry.second){
        links.bindings(entry.second,[&](CDmElement *target,bool rotation){
            send(ctx,entry.first,&target->GetId(),rotation);
        });
    }
}
// Resolve control names within a unique camera or light animation set.
// The callback borrows both IDs and the name for the duration of the call.
void QtScenePresetBindings(void *ptr,void *ctx,
    void (*send)(void*,const void*,bool,const char*,const void*,bool)){
    using namespace StaticTransformPresets;
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    if(!shot || !send)return;
    auto &sets=shot->GetAnimationSets();
    std::map<CDmElement*,int> ownerCounts;
    for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
        for(auto field:{"camera","light"})
            if(auto owner=set->GetValueElement<CDmElement>(field))++ownerCounts[owner];
    }
    Links links(shot);
    for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
        auto camera=set->GetValueElement<CDmElement>("camera");
        auto light=set->GetValueElement<CDmElement>("light");
        if((camera && light) || (!camera && !light) || set->GetValueElement<CDmElement>("gameModel"))continue;
        auto owner=camera?camera:light;
        if(ownerCounts[owner]!=1 || (camera && !CastElement<CDmeCamera>(owner)) ||
           (light && !CastElement<CDmeProjectedLight>(owner)))continue;
        for(auto entry:namesFor(set))if(entry.second){
            links.bindings(entry.second,[&](CDmElement *target,bool rotation){
                send(ctx,&owner->GetId(),light!=nullptr,entry.first,&target->GetId(),rotation);
            });
        }
    }
}
static void ReadImportedTransforms(CDmePresetGroup *group,void *ctx,QtImportedTransformValue send,
                                   bool allowHidden=false){
    using namespace StaticTransformPresets;
    readGroup(group,[&](const char *name,const char *pose,CDmElement *item){
        for(int axis=0;axis<2;++axis){
            float data[4]={};
            if(readValue(item,axis!=0,data))send(ctx,name,pose,item->GetName(),axis!=0,data);
        }
    },allowHidden);
}
void QtReadTransformPresets(void *ptr,int model,void *ctx,QtTransformPresetValue send){
    using namespace StaticTransformPresets;
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    if(!shot || !send)return;
    auto &sets=shot->GetAnimationSets();
    std::vector<CDmeAnimationSet*> sources;
    for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
        auto game=set->GetValueElement<CDmeGameModel>("gameModel");
        if((game?int(game->GetHandle()):-1)==model && set->GetPresetGroups().Count())
            sources.push_back(set);
    }
    if(sources.empty())return;
    Links links(shot);
    for(auto set:sources){
        auto byName=namesFor(set);
        auto &groups=set->GetPresetGroups();
        auto repeatedGroups=duplicates(groups);
        for(int i=0;i<groups.Count();++i){
            auto group=groups[i];
            if(!group || repeatedGroups.count(group->GetName()))continue;
            readGroup(group,[&](const char *name,const char *pose,CDmElement *item){
                auto it=byName.find(item->GetName());
                if(it==byName.end() || !it->second)return;
                links.bindings(it->second,[&](CDmElement *target,bool rotation){
                    float data[4]={};
                    if(readValue(item,rotation,data))send(ctx,name,pose,&target->GetId(),rotation,data);
                });
            });
        }
    }
}

namespace AnimatedPresets {
struct Stream {
    std::string name;
    int kind;
    std::vector<PoseKey> keys;
};
static bool unpack(float f,float *v){
    v[0]=f;return IsFinite(f);
}
static bool unpack(const Vector &p,float *v){
    if(!p.IsValid())return false;
    v[0]=p.x;v[1]=p.y;v[2]=p.z;return true;
}
static bool unpack(const Quaternion &q,float *v){
    float length=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    if(!IsFinite(length) || length<1.e-10f)return false;
    float r=fabsf(length-1.f)<1.e-6f?1.f:1.f/sqrtf(length);
    v[0]=q.x*r;v[1]=q.y*r;v[2]=q.z*r;v[3]=q.w*r;return true;
}
// Retail AddKeysToPreset stores separate time arrays for each component.
// Never combine left/right key times or reinterpret these as movie frames.
template<class T> static bool append(std::vector<Stream> &streams,CDmElement *item,
        const char *values,const char *times,int kind,const char *prefix=""){
    if(!item->HasAttribute(values) && !item->HasAttribute(times))return true;
    auto type=kind==0?AT_FLOAT_ARRAY:kind==1?AT_VECTOR3_ARRAY:AT_QUATERNION_ARRAY;
    if(!item->HasAttribute(values,type) || !item->HasAttribute(times,AT_TIME_ARRAY))return false;
    CDmrArrayConst<T> data(item,values);
    CDmrArrayConst<DmeTime_t> ticks(item,times);
    if(data.Count()!=ticks.Count())return false;
    if(!data.Count())return true;
    Stream line={std::string(prefix)+item->GetName(),kind,{}};
    line.keys.reserve(data.Count());
    for(int i=0;i<data.Count();++i){
        if(ticks[i]==DMETIME_INVALID || ticks[i]==DMETIME_MINTIME || ticks[i]==DMETIME_MAXTIME)return false;
        PoseKey key={};key.tick=ticks[i].GetTenthsOfMS();
        if((i && key.tick<=line.keys.back().tick) || !unpack(data[i],key.v))return false;
        line.keys.push_back(key);
    }
    streams.push_back(std::move(line));
    return true;
}
static bool readControl(std::vector<Stream> &streams,CDmElement *item,CDmePreset *pose,int offset){
    if(!item || !*item->GetName())return false;
    if(offset){
        if(stricmp(item->GetTypeString(),"DmElement") || item->GetFileId()!=pose->GetFileId())return false;
        for(auto field:{AS_VALUE_ATTR,AS_VALUE_LEFT_ATTR,AS_VALUE_RIGHT_ATTR,AS_VALUE_POSITION_ATTR,
                        AS_VALUE_ORIENTATION_ATTR,"balance","multilevel"})
            if(item->HasAttribute(field))return false;
    }
    const auto start=streams.size();
    if(!append<float>(streams,item,AS_VALUES_ATTR,AS_TIMES_ATTR,0) ||
       !append<float>(streams,item,AS_VALUES_LEFT_ATTR,AS_TIMES_LEFT_ATTR,0,"left_") ||
       !append<float>(streams,item,AS_VALUES_RIGHT_ATTR,AS_TIMES_RIGHT_ATTR,0,"right_"))return false;
    const auto firstTransform=streams.size();
    if(!append<Vector>(streams,item,AS_VALUES_POSITION_ATTR,AS_TIMES_POSITION_ATTR,1) ||
       !append<Quaternion>(streams,item,AS_VALUES_ORIENTATION_ATTR,AS_TIMES_ORIENTATION_ATTR,2))return false;
    if(!offset)return true;
    // World transforms need both components, each with its own time array.
    // Only target controls may carry scalar channels instead.
    if(firstTransform!=start)return offset==4 && !item->HasAttribute(AS_VALUES_POSITION_ATTR) &&
        !item->HasAttribute(AS_VALUES_ORIENTATION_ATTR);
    if(item->HasAttribute(AS_VALUES_ATTR) || item->HasAttribute(AS_VALUES_LEFT_ATTR) ||
       item->HasAttribute(AS_VALUES_RIGHT_ATTR))return false;
    if(streams.size()!=firstTransform+2)return false;
    streams[firstTransform].kind+=offset;
    streams[firstTransform+1].kind+=offset;
    return true;
}
static bool read(CDmePreset *pose,std::vector<Stream> &streams){
    auto &values=pose->GetControlValues();
    if(!values.Count() || !StaticTransformPresets::duplicates(values).empty())return false;
    CDmElement *anchor=nullptr;
    if(!LocalPreset(pose)){
        if(!pose->HasAttribute("anchor",AT_ELEMENT))return false;
        anchor=pose->GetValueElement<CDmElement>("anchor");
        if(!readControl(streams,anchor,pose,2))return false;
    }
    for(int i=0;i<values.Count();++i){
        auto item=values[i];
        if(!readControl(streams,item,pose,anchor?4:0))return false;
        // A selected anchor reuses its reference element as a target.
        if(anchor && item!=anchor && !stricmp(item->GetName(),anchor->GetName()))return false;
    }
    // A raw left_* control and a stereo leftValues array can alias.
    std::set<const char*,StaticTransformPresets::Less> names[7];
    for(auto &line:streams)if(!names[line.kind].insert(line.name.c_str()).second)return false;
    return true;
}
static void group(CDmePresetGroup *g,void *ctx,QtAnimatedValue send,bool allowHidden=false){
    if(!StaticPresetGroup(g,allowHidden) || !*g->GetName())return;
    auto &poses=g->GetPresets();
    auto repeated=StaticTransformPresets::duplicates(poses);
    for(int i=0;i<poses.Count();++i){
        auto p=poses[i];
        if(!NonProceduralPreset(p) || !p->HasAttribute("animated",AT_BOOL) || !p->GetValue<bool>("animated") ||
           !*p->GetName() || repeated.count(p->GetName()))continue;
        std::vector<Stream> streams;
        if(!read(p,streams))continue;
        for(auto &line:streams)
            send(ctx,g->GetName(),p->GetName(),line.name.c_str(),line.kind,line.keys.data(),int(line.keys.size()));
    }
}
}
template<class Receive> static void UniquePresetGroups(void *ptr,int model,Receive receive){
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    if(!shot)return;
    auto selected=StaticTransformPresets::modelSet(shot,model);
    if(model!=-1 && !selected)return;
    std::map<const char*,CDmePresetGroup*,StaticTransformPresets::Less> groups;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
        if(selected?set!=selected:set->GetValueElement<CDmeGameModel>("gameModel")!=nullptr)continue;
        auto &list=set->GetPresetGroups();
        for(int j=0;j<list.Count();++j)if(auto g=list[j]){
            if(!StaticPresetGroup(g))continue;
            auto result=groups.emplace(g->GetName(),g);
            if(!result.second)result.first->second=nullptr;
        }
    }
    for(auto &entry:groups)if(entry.second)receive(entry.second);
}
void QtReadAnimatedPresets(void *ptr,int model,void *ctx,QtAnimatedValue send){
    if(send)UniquePresetGroups(ptr,model,[&](CDmePresetGroup *g){AnimatedPresets::group(g,ctx,send);});
}

namespace AnchoredPresets {
struct Value {
    const char *name=nullptr;
    float data[7]={};
    int fields=0;
};
static bool readValue(CDmElement *item,Value &value){
    if(!item || !*item->GetName() || stricmp(item->GetTypeString(),"DmElement"))return false;
    value.name=item->GetName();
    for(auto field:{AS_VALUES_ATTR,AS_TIMES_ATTR,AS_VALUES_LEFT_ATTR,AS_TIMES_LEFT_ATTR,
                    AS_VALUES_RIGHT_ATTR,AS_TIMES_RIGHT_ATTR,AS_VALUES_POSITION_ATTR,
                    AS_TIMES_POSITION_ATTR,AS_VALUES_ORIENTATION_ATTR,AS_TIMES_ORIENTATION_ATTR})
        if(item->HasAttribute(field))return false;
    const char *fields[]={"value","leftValue","rightValue","balance","multilevel"};
    if(item->HasAttribute("valuePosition") || item->HasAttribute("valueOrientation")){
        for(auto field:fields)if(item->HasAttribute(field))return false;
        return StaticTransformPresets::readValue(item,false,value.data) &&
               StaticTransformPresets::readValue(item,true,value.data+3);
    }
    value.data[3]=value.data[4]=.5f;
    for(int i=0;i<5;++i)if(item->HasAttribute(fields[i])){
        if(!item->HasAttribute(fields[i],AT_FLOAT))return false;
        value.data[i]=item->GetValue<float>(fields[i]);
        if(!IsFinite(value.data[i]))return false;
        value.fields|=1<<i;
    }
    return (value.fields&23)!=0;
}
static void pose(CDmePresetGroup *g,CDmePreset *p,void *ctx,QtAnchorValue send,QtFaceValue face){
    if(!NonProceduralPreset(p) || !*p->GetName() || !p->HasAttribute("anchor",AT_ELEMENT) ||
       (p->HasAttribute("animated") && (!p->HasAttribute("animated",AT_BOOL) || p->GetValue<bool>("animated"))))return;
    auto anchor=p->GetValueElement<CDmElement>("anchor");
    Value reference;
    if(!readValue(anchor,reference) || reference.fields || anchor->GetFileId()!=p->GetFileId())return;
    auto &items=p->GetControlValues();
    if(!items.Count() || !StaticTransformPresets::duplicates(items).empty())return;
    // Retail can store the anchor separately or reuse the exact selected
    // element. A different node with the same name is an ambiguous pose.
    std::vector<Value> controls;
    for(int i=0;i<items.Count();++i){
        auto item=items[i];
        Value target;
        if(!readValue(item,target) || item->GetFileId()!=p->GetFileId() ||
           (item!=anchor && !stricmp(target.name,reference.name)))return;
        controls.push_back(target);
    }
    const char *group=g->GetName(),*name=p->GetName();
    if(send)send(ctx,group,name,reference.name,true,reference.data);
    for(auto &v:controls){
        if(v.fields){if(face)face(ctx,group,name,v.name,v.fields,v.data);}
        else if(send)send(ctx,group,name,v.name,false,v.data);
    }
}
static void group(CDmePresetGroup *g,void *ctx,QtAnchorValue send,QtFaceValue face,bool allowHidden=false){
    if(!StaticPresetGroup(g,allowHidden) || !*g->GetName())return;
    auto &poses=g->GetPresets();
    auto repeated=StaticTransformPresets::duplicates(poses);
    for(int i=0;i<poses.Count();++i)if(auto p=poses[i])
        if(!repeated.count(p->GetName()))pose(g,p,ctx,send,face);
}
}
void QtReadAnchoredPresets(void *ptr,int model,void *ctx,QtAnchorValue send,QtFaceValue face){
    if(send)UniquePresetGroups(ptr,model,[&](CDmePresetGroup *g){AnchoredPresets::group(g,ctx,send,face);});
}

void QtImportPresetGroup(const char *data,int size,QtFaceValue send,const QtMountedReader &reader){
    ParsePresetGroup(data,size,[&](CDmePresetGroup *group){
        if(send)ReadFaceGroup(group,reader.values,send);
        if(reader.transform)ReadImportedTransforms(group,reader.values,reader.transform);
        if(reader.animated)AnimatedPresets::group(group,reader.values,reader.animated);
        if(reader.anchor)AnchoredPresets::group(group,reader.values,reader.anchor,reader.anchorFace);
    });
}

static void ReadMountedFaceGroup(const char *path,void *ctx,QtFaceValue send,const QtMountedReader &reader){
    auto fs=g_pFullFileSystem;
    auto f=fs->Open(path,"rb","GAME");
    if(!f)return;
    unsigned size=fs->Size(f);
    if(!size || size>16*1024*1024){fs->Close(f);return;}
    std::vector<char> data(size+1);
    int count=fs->Read(data.data(),size,f);fs->Close(f);
    if(count!=int(size))return;
    ParsePresetGroup(data.data(),count,[&](CDmePresetGroup *group){
        const char *name=group->GetName();
        if(!stricmp(name,"procedural"))return;
        const bool visible=group->GetValue<bool>("visible",true);
        if(reader.info){
            reader.info(ctx,path,name,visible,nullptr);
            const auto &presets=group->GetPresets();
            for(int i=0;i<presets.Count();++i)if(auto pose=presets[i]){
                const char *label=pose->GetName();
                if(label && *label)reader.info(ctx,path,name,visible,label);
            }
        }
        if(send)ReadFaceValues(group,reader.values,send);
        if(reader.transform)ReadImportedTransforms(group,reader.values,reader.transform,true);
        if(reader.animated)AnimatedPresets::group(group,reader.values,reader.animated,true);
        if(reader.anchor || reader.anchorFace)
            AnchoredPresets::group(group,reader.values,reader.anchor,reader.anchorFace,true);
        if(reader.finish)reader.finish(ctx,reader.values,visible);
    });
}
// Stock 0x72ccb0 mounts shared camera and light groups from GAME.
void QtReadScenePresets(bool light,void *ctx,QtFaceValue send,const QtMountedReader &reader){
    CDisableUndoScopeGuard scope;
    const char *dir="elements/presets/";
    std::string pattern=std::string(dir)+(light?"light_*.pre":"camera_*.pre");
    std::set<std::string> paths;
    FileFindHandle_t handle=FILESYSTEM_INVALID_FIND_HANDLE;
    for(auto file=g_pFullFileSystem->FindFirstEx(pattern.c_str(),"GAME",&handle);file;file=g_pFullFileSystem->FindNext(handle)){
        if(!g_pFullFileSystem->FindIsDirectory(handle))paths.insert(std::string(dir)+file);
    }
    if(handle!=FILESYSTEM_INVALID_FIND_HANDLE)g_pFullFileSystem->FindClose(handle);
    for(auto &file:paths)ReadMountedFaceGroup(file.c_str(),ctx,send,reader);
}
void QtReadFacePresets(void *ptr,int model,const char *path,void *ctx,QtFaceValue send,const QtMountedReader *reader){
    CDisableUndoScopeGuard scope;
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    if(!shot || (!send && !reader))return;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
        auto game=set->GetValueElement<CDmeGameModel>("gameModel");
        if(!game || int(game->GetHandle())!=model)continue;
        auto &groups=set->GetPresetGroups();
        if(send)for(int j=0;j<groups.Count();++j)ReadFaceGroup(groups[j],ctx,send);
    }
    if(!reader || !path)return;
    std::string name=path;
    std::replace(name.begin(),name.end(),'\\','/');
    if(name.size()<12 || name.size()>240 || strnicmp(name.c_str(),"models/",7) ||
       stricmp(name.c_str()+name.size()-4,".mdl") || name.find("..")!=std::string::npos ||
       name.find_first_of(":*?")!=std::string::npos)return;
    std::string dir=name.substr(0,name.rfind('/')+1),pattern=name.substr(0,name.size()-4)+"*.pre";
    std::set<std::string> paths;
    FileFindHandle_t handle=FILESYSTEM_INVALID_FIND_HANDLE;
    for(auto file=g_pFullFileSystem->FindFirstEx(pattern.c_str(),"GAME",&handle);file;file=g_pFullFileSystem->FindNext(handle)){
        if(!g_pFullFileSystem->FindIsDirectory(handle))paths.insert(dir+file);
    }
    if(handle!=FILESYSTEM_INVALID_FIND_HANDLE)g_pFullFileSystem->FindClose(handle);
    for(auto &file:paths)ReadMountedFaceGroup(file.c_str(),ctx,send,*reader);
}

#include "movieobjects/dmephonememapping.h"
#include "datacache/imdlcache.h"
#include "phonemeconverter.h"
#include "studio.h"
IMDLCache *QtScriptModelCache();

bool QtFaceposerModel(void *ptr,int model,bool phonemes,bool &hasGroup,void *ctx,
                      void (*range)(void*,const char*,float,float),void (*mapping)(void*,const char*,const char*)){
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    auto cache=QtScriptModelCache();
    if(!shot || !cache)return false;
    CDmeAnimationSet *set=nullptr;
    CDmeGameModel *game=nullptr;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(auto entry=sets[i]){
        auto target=entry->GetValueElement<CDmeGameModel>("gameModel");
        if(!target || int(target->GetHandle())!=model)continue;
        if(set)return false;
        set=entry;game=target;
    }
    if(!game)return false;
    const char *path=game->GetModelName();
    if(!path || !*path || *path=='*')return false;
    auto handle=cache->FindMDL(path);
    if(handle==MDLHANDLE_INVALID)return false;
    auto hdr=cache->LockStudioHdr(handle);
    const bool loaded=hdr && !cache->IsErrorModel(handle);
    if(loaded)for(auto i=LocalFlexController_t(0);i<hdr->numflexcontrollers;++i){
        auto flex=hdr->pFlexcontroller(i);
        range(ctx,flex->pszName(),flex->min,flex->max);
    }
    if(hdr)cache->UnlockStudioHdr(handle);
    cache->Release(handle);
    if(!loaded)return false;
    hasGroup=set->FindPresetGroup(phonemes?"phoneme":"expressions")!=nullptr;
    if(phonemes){
        auto &map=set->GetPhonemeMap();
        if(map.Count()){
            for(int i=0;i<map.Count();++i)if(auto entry=map[i])mapping(ctx,entry->GetName(),entry->GetValueString("preset"));
        }else for(int i=0;i<NumPhonemes();++i){
            auto raw=NameForPhonemeByIndex(i);
            auto name=std::string("p_")+raw;
            mapping(ctx,raw,name.c_str());
        }
    }
    return true;
}

const char *QtPhonemeDescription(const char *name,int &code){
    int index=TextToPhonemeIndex(name);
    code=CodeForPhonemeByIndex(index);
    return DescForPhonemeByIndex(index);
}
// CDmeAnimationSet::RestoreDefaultPhonemeMap includes non-standard aliases.
void QtPhonemeDefaults(void *ctx,void (*send)(void*,const char*)){
    for(int i=0;i<NumPhonemes();++i)send(ctx,NameForPhonemeByIndex(i));
}
bool QtHL2Phonemes(void *ctx,void (*send)(void*,const char*,int)){
    auto fs=g_pFullFileSystem;
    if(!fs || !send)return false;
    auto file=fs->Open("expressions/phonemes.txt","rb","GAME");
    if(!file)return false;
    unsigned size=fs->Size(file);
    if(!size || size>16*1024*1024){fs->Close(file);return false;}
    std::vector<char> bytes(size);
    int got=fs->Read(bytes.data(),int(size),file);
    fs->Close(file);
    if(got!=int(size) || memchr(bytes.data(),0,size))return false;
    send(ctx,bytes.data(),got);return true;
}
void QtStandardPhonemes(void *ctx,void (*send)(void*,const char*)){
    for(int i=0;i<NumPhonemes();++i)if(IsStandardPhoneme(i))send(ctx,NameForPhonemeByIndex(i));
}
int QtSpeechTick(const QtLog &b,int filmTick){
    auto shot=static_cast<CDmeFilmClip*>(b.shot);
    auto clip=static_cast<CDmeChannelsClip*>(b.clip);
    auto time=DmeTime_t(filmTick);
    if(!b.movieLevel)time=shot->ToChildMediaTime(time,false);
    return clip->ToChildMediaTime(time,false).GetTenthsOfMS();
}
void QtSpeechMap(void *ptr,int model,void *ctx,void (*add)(void*,const char*,const char*)){
    auto shot=static_cast<CDmeFilmClip*>(ptr);if(!shot)return;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(auto set=sets[i]){
        auto game=set->GetValueElement<CDmeGameModel>("gameModel");
        if(!game || int(game->GetHandle())!=model)continue;
        auto &map=set->GetPhonemeMap();
        for(int j=0;j<map.Count();++j)if(auto entry=map[j])add(ctx,entry->GetName(),entry->GetValueString("preset"));
    }
}
