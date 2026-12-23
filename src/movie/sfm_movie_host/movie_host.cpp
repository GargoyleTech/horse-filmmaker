#include "movie_host.h"
#include "tier1/tier1.h"
#include "tier2/tier2.h"
#include "filesystem.h"
#include "datamodel/dmelement.h"
#include "datamodel/idatamodel.h"
#include "datamodel/dmattributevar.h"
#include "datamodel/dmelementfactoryhelper.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmecamera.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmelog.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmetransformcontrol.h"
#include "sfmobjects/dmeprojectedlight.h"
#include <vector>
#include <unordered_set>
#include <unordered_map>


class CBatchTemp : public CDmeDag { DEFINE_ELEMENT(CBatchTemp,CDmeDag); };
IMPLEMENT_ELEMENT_FACTORY(DmeGameTempEnt,CBatchTemp);
void CBatchTemp::OnConstruction(){}
void CBatchTemp::OnDestruction(){}
class CBatchParticle : public CDmeDag { DEFINE_ELEMENT(CBatchParticle,CDmeDag); public: float age=0; int stop=INT_MAX; };
IMPLEMENT_ELEMENT_FACTORY(DmeGameParticleSystem,CBatchParticle);
void CBatchParticle::OnConstruction(){}
void CBatchParticle::OnDestruction(){}
float SfmMovieParticleAge(CDmeDag *dag){return static_cast<CBatchParticle*>(dag)->age;}
int SfmMovieParticleStop(CDmeDag *dag){return static_cast<CBatchParticle*>(dag)->stop;}

// Retail ifm.dll registers these FX clip types (src/tools/ifm dme*fxclip.cpp
// and elements/dmetextfxclip.cpp). Without a factory a loaded clip is a plain
// DmElement, CDmeTrack::GetClip returns null and the clip leaves the timeline.
// Only the attributes and OnConstruction defaults are ported. The materials
// stay out: x64_runtime overlays.cpp renders the effects on the CPU from these
// attribute values, and the text and engine post effects are not rendered.
class CDmeColorCorrectionFXClip : public CDmeFXClip {
    DEFINE_ELEMENT(CDmeColorCorrectionFXClip,CDmeFXClip);
    CDmaString m_sLookupName;
    CDmaVar<float> m_flWeight;
};
IMPLEMENT_FX_CLIP_ELEMENT_FACTORY(DmeColorCorrectionFXClip,CDmeColorCorrectionFXClip,"Color Correction Effect");
void CDmeColorCorrectionFXClip::OnConstruction(){
    m_sLookupName.Init(this,"filename");
    m_flWeight.Init(this,"weight");
    m_flWeight=1.0f;
}
void CDmeColorCorrectionFXClip::OnDestruction(){}

class CDmeEnginePostFXClip : public CDmeFXClip {
    DEFINE_ELEMENT(CDmeEnginePostFXClip,CDmeFXClip);
    CDmaVar<bool> m_bBloomEnable;
    CDmaVar<float> m_flBloomAmount;
    CDmaVar<bool> m_bVignetteEnable;
    CDmaVar<bool> m_bNoiseEnable;
    CDmaVar<float> m_flNoiseScale;
    CDmaVar<bool> m_bLocalContrastEnable;
    CDmaVar<float> m_flLocalContrastScale;
    CDmaVar<float> m_flLocalContrastMidToneMask;
    CDmaVar<float> m_flLocalContrastVignetteStart;
    CDmaVar<float> m_flLocalContrastVignetteEnd;
    CDmaVar<float> m_flLocalContrastEdgeScale;
    CDmaVar<bool> m_bBlurredVignetteEnable;
    CDmaVar<float> m_flBlurredVignetteScale;
    CDmaString m_CCOperatorName;
    CDmaVar<float> m_flCCWeight;
    CDmaVar<bool> m_bTVGamma;
    CDmaVar<bool> m_bDesaturateEnable;
    CDmaVar<float> m_flDesaturation;
};
IMPLEMENT_FX_CLIP_ELEMENT_FACTORY(DmeEnginePostFXClip,CDmeEnginePostFXClip,"Engine Post Effect");
void CDmeEnginePostFXClip::OnConstruction(){
    m_bBloomEnable.Init(this,"bloom");
    m_flBloomAmount.Init(this,"bloomAmount");
    m_bVignetteEnable.Init(this,"vignette");
    m_bNoiseEnable.Init(this,"noise");
    m_flNoiseScale.Init(this,"noiseScale");
    m_bLocalContrastEnable.Init(this,"localContrast");
    m_flLocalContrastScale.Init(this,"localContrastScale");
    m_flLocalContrastMidToneMask.Init(this,"localContrastMidToneMask");
    m_flLocalContrastVignetteStart.Init(this,"localContrastVignetteStart");
    m_flLocalContrastVignetteEnd.Init(this,"localContrastVignetteEnd");
    m_flLocalContrastEdgeScale.Init(this,"localContrastEdgeScale");
    m_bBlurredVignetteEnable.Init(this,"blurredVignette");
    m_flBlurredVignetteScale.Init(this,"blurredVignetteScale");
    m_CCOperatorName.InitAndSet(this,"colorCorrectionTexture","filename",FATTRIB_HAS_CALLBACK);
    m_flCCWeight.Init(this,"colorCorrectionWeight");
    m_bTVGamma.Init(this,"TVGamma");
    m_bDesaturateEnable.Init(this,"Desaturation Enable");
    m_flDesaturation.Init(this,"Desaturation");
    m_bTVGamma=false;
    m_bDesaturateEnable=false;
    m_flDesaturation=0.0f;
    m_bBloomEnable=false;
    m_flBloomAmount=0.0f;
    m_bVignetteEnable=true;
    m_bNoiseEnable=true;
    m_flNoiseScale=1.0f;
    m_bLocalContrastEnable=true;
    m_flLocalContrastScale=0.5f;
    m_flLocalContrastMidToneMask=0.0f;
    m_flLocalContrastVignetteStart=0.7f;
    m_flLocalContrastVignetteEnd=1.0f;
    m_flLocalContrastEdgeScale=0.0f;
    m_bBlurredVignetteEnable=false;
    m_flBlurredVignetteScale=0.0f;
    m_flCCWeight=1.0f;
}
void CDmeEnginePostFXClip::OnDestruction(){}

class CDmeHSLGrainFXClip : public CDmeFXClip {
    DEFINE_ELEMENT(CDmeHSLGrainFXClip,CDmeFXClip);
    CDmaVar<float> m_flHueNoiseScale;
    CDmaVar<float> m_flSaturationNoiseScale;
    CDmaVar<float> m_flLightnessNoiseScale;
};
IMPLEMENT_FX_CLIP_ELEMENT_FACTORY(DmeHSLGrainFXClip,CDmeHSLGrainFXClip,"HSL Grain Effect");
void CDmeHSLGrainFXClip::OnConstruction(){
    m_flHueNoiseScale.Init(this,"hue");
    m_flSaturationNoiseScale.Init(this,"saturation");
    m_flLightnessNoiseScale.Init(this,"lightness");
    m_flHueNoiseScale=0.0f;
    m_flSaturationNoiseScale=0.0f;
    m_flLightnessNoiseScale=0.075f;
}
void CDmeHSLGrainFXClip::OnDestruction(){}

// Retail OnConstruction 0x244890 leaves the alignment, offset and speed at 0.
class CDmeTextFXClip : public CDmeFXClip {
    DEFINE_ELEMENT(CDmeTextFXClip,CDmeFXClip);
    CDmaColor m_TextColor;
    CDmaVar<int> m_nHorizontalAlignment;
    CDmaVar<int> m_nVerticalAlignment;
    CDmaVar<int> m_nXOffset;
    CDmaVar<int> m_nYOffset;
    CDmaVar<int> m_nXSpeed;
    CDmaVar<int> m_nYSpeed;
    CDmaString m_Font;
};
IMPLEMENT_FX_CLIP_ELEMENT_FACTORY(DmeTextFXClip,CDmeTextFXClip,"Text Effect");
void CDmeTextFXClip::OnConstruction(){
    m_nHorizontalAlignment.Init(this,"horizontalAlignment");
    m_nVerticalAlignment.Init(this,"verticalAlignment");
    m_nXOffset.Init(this,"xOffset");
    m_nYOffset.Init(this,"yOffset");
    m_nXSpeed.Init(this,"xSpeed");
    m_nYSpeed.Init(this,"ySpeed");
    m_TextColor.InitAndSet(this,"textColor",Color(255,255,255,255));
    m_Font.InitAndSet(this,"font","DefaultLarge");
}
void CDmeTextFXClip::OnDestruction(){}

class CDmeViewportFXClip : public CDmeFXClip {
    DEFINE_ELEMENT(CDmeViewportFXClip,CDmeFXClip);
    CDmaVar<float> m_flScaleX;
    CDmaVar<float> m_flScaleY;
    CDmaVar<float> m_flOffsetX;
    CDmaVar<float> m_flOffsetY;
};
IMPLEMENT_FX_CLIP_ELEMENT_FACTORY(DmeViewportFXClip,CDmeViewportFXClip,"Viewport Effect");
void CDmeViewportFXClip::OnConstruction(){
    m_flScaleX.Init(this,"scalex");
    m_flScaleY.Init(this,"scaley");
    m_flOffsetX.Init(this,"offsetx");
    m_flOffsetY.Init(this,"offsety");
    m_flScaleX=m_flScaleY=1.0f;
    m_flOffsetX=m_flOffsetY=0.0f;
}
void CDmeViewportFXClip::OnDestruction(){}
// A falling simulation key holds a visible collection. An initial false
// key (before birth) has no collection. Ignore redundant trailing false keys.
static int ParticleStopLayer(const CDmeTypedLogLayer<bool> *layer,CDmeChannelsClip *clip,DmeTime_t local){
    if(!layer)return INT_MAX;
    int i=layer->GetKeyCount()-1;
    while(i>=0 && layer->GetKeyTime(i)>local)--i;
    if(i<1 || layer->GetKeyValue(i))return INT_MAX;
    while(i>0 && !layer->GetKeyValue(i-1))--i;
    if(!i)return INT_MAX;
    auto at=clip->FromChildMediaTime(layer->GetKeyTime(i),false);
    return at>clip->GetStartTime()?at.GetTenthsOfMS():INT_MAX;
}
static int ParticleStop(CDmeChannel *ch,CDmeChannelsClip *clip,DmeTime_t local){
    auto log=ch->GetValueElement<CDmeTypedLog<bool>>("log");
    auto layer=log && log->GetNumLayers()==1?log->GetLayer(0):nullptr;
    if(!layer || layer->IsCompressed())return INT_MAX;
    return ParticleStopLayer(layer,clip,local);
}
template<class T>
static bool EqualLayerKeys(const CDmeLogLayer *layer,int k0,int k1){
    auto typed=static_cast<const CDmeTypedLogLayer<T>*>(layer);
    return typed->GetKeyValue(k0)==typed->GetKeyValue(k1);
}
static int FindLayerKeyBinary(const CDmeLogLayer *layer,int count,DmeTime_t time){
    if(count<=0 || time<layer->GetKeyTime(0))return -1;
    int lo=0,hi=count;
    while(lo+1<hi){
        int mid=lo+(hi-lo)/2;
        if(layer->GetKeyTime(mid)<=time)lo=mid;
        else hi=mid;
    }
    return lo;
}
static bool IsChannelConstantInRange(CDmeChannel *ch,DmeTime_t minT,DmeTime_t maxT){
    CDmeLog *log=ch->GetLog();
    if(!log)return true;
    if(log->IsEmpty() && !log->HasDefaultValue() && ch->GetFromAttribute()!=nullptr)return false;
    const int layers=log->GetNumLayers();
    if(layers==0)return true;
    if(log->IsConstantValued() && !log->IsUsingCurveTypes())return true;
    if(layers!=1)return false;
    const CDmeLogLayer *layer=log->GetLayer(0);
    if(!layer || layer->IsCompressed())return false;
    const int count=layer->GetKeyCount();
    if(count<=1)return true;
    if(layer->IsUsingCurveTypes())return false;
    if(maxT<layer->GetKeyTime(0) || minT>=layer->GetKeyTime(count-1))return true;
    const int k0=FindLayerKeyBinary(layer,count,minT);
    const int k1=FindLayerKeyBinary(layer,count,maxT);
    if(k0!=k1)return false;
    if(k0<0 || k0>=count-1)return true;
    if(maxT>=layer->GetKeyTime(k0+1))return false;
    switch(layer->GetDataType()){
    case AT_BOOL:
    case AT_INT:
        return true;
    case AT_FLOAT:
        return EqualLayerKeys<float>(layer,k0,k0+1);
    case AT_VECTOR2:
        return EqualLayerKeys<Vector2D>(layer,k0,k0+1);
    case AT_VECTOR3:
        return EqualLayerKeys<Vector>(layer,k0,k0+1);
    case AT_VECTOR4:
        return EqualLayerKeys<Vector4D>(layer,k0,k0+1);
    case AT_QANGLE:
        return EqualLayerKeys<QAngle>(layer,k0,k0+1);
    case AT_QUATERNION:
        return EqualLayerKeys<Quaternion>(layer,k0,k0+1);
    case AT_COLOR:
        return EqualLayerKeys<Color>(layer,k0,k0+1);
    default:
        return false;
    }
}
#include <cmath>
#include <cstring>
#include "render_profile.inl"
#include "shot_operators.inl"

// Force extraction of factory-bearing members, even without direct calls.
#define REQUIRE_FACTORY(name) __pragma(comment(linker,"/include:?g_CDme" #name "LinkerHack@@3PEAVCDme" #name "@@EA"))
REQUIRE_FACTORY(FilmClip)
REQUIRE_FACTORY(Camera)
REQUIRE_FACTORY(Track)
REQUIRE_FACTORY(TrackGroup)
REQUIRE_FACTORY(TimeFrame)
REQUIRE_FACTORY(Dag)
REQUIRE_FACTORY(Transform)
REQUIRE_FACTORY(TransformControl)
REQUIRE_FACTORY(Channel)
REQUIRE_FACTORY(ProjectedLight)
REQUIRE_FACTORY(AnimationSet)
REQUIRE_FACTORY(RigHandle)
REQUIRE_FACTORY(RigIKConstraintOperator)
REQUIRE_FACTORY(GameModel)
REQUIRE_FACTORY(ExpressionOperator)
REQUIRE_FACTORY(ConnectionOperator)
REQUIRE_FACTORY(AttributeReference)
REQUIRE_FACTORY(PackVector3Operator)
REQUIRE_FACTORY(PackColorOperator)
#undef REQUIRE_FACTORY

namespace {
class Session20 final : public IDmFormatUpdater {
public:
    const char* GetName() const override { return "sfm_session"; }
    const char* GetDescription() const override { return "SFM session"; }
    const char* GetExtension() const override { return "dmx"; }
    int GetCurrentVersion() const override { return 20; }
    const char* GetDefaultEncoding() const override { return "binary"; }
    bool Update(CDmElement **root,int version) override { return root && *root && version==20; }
};
Session20 session;
// Reuse channel bindings only within a synchronous group. Times, clip
// membership, gate values and operator outputs are evaluated every sample.
struct ShutterBindings {
    struct Clock {CDmeChannel *channel;size_t slot;};
    struct Gate {
        enum Kind { Visible, Simulating, Active };
        Kind kind;
        int targetId;
        CDmeChannel *channel;
        CDmElement *target;
        CBatchParticle *particle;
        const CDmeTypedLogLayer<bool> *boolLayer;
        CDmeTypedLog<bool> *typedLog;
    };
    struct Clip {
        std::vector<Clock> clocks;
        std::vector<Gate> gates;
    };
    struct ChannelEntry {
        CDmeChannel *channel=nullptr;
        unsigned stamp=0;
        unsigned classifyStamp=0;
        int placements=0;
        DmeTime_t minTime{},maxTime{};
        bool isConstant=false;
    };
    std::unordered_map<CDmeChannelsClip*,Clip> clips;
    std::unordered_map<CDmeChannel*,size_t> slots;
    std::vector<ChannelEntry> entries;
    std::unordered_map<CDmElement*,int> targetIds;
    std::vector<unsigned> controlledStamp,liveStamp,triggerStamp,heldStamp;
    std::unordered_map<CDmeFilmClip*,std::vector<CDmAttribute*>> exprTimeAttrs;
    std::unordered_map<CDmAttribute*,int> attrWriters;
    unsigned targetGen=0;
    bool hasWindow=false,pruneChannels=false,classified=false;
    int minOffset=0,maxOffset=0;
    uint64_t planSerial=0;
    int ensureTarget(CDmElement *target){
        auto ins=targetIds.try_emplace(target,int(controlledStamp.size()));
        if(ins.second){
            controlledStamp.push_back(0);
            liveStamp.push_back(0);
            triggerStamp.push_back(0);
            heldStamp.push_back(0);
            ++targetGen;
        }
        return ins.first->second;
    }
    int findTarget(CDmElement *target)const{
        auto it=targetIds.find(target);
        return it==targetIds.end()?-1:it->second;
    }
    // A synchronous shutter group can reuse type checks and attribute
    // lookups. Never reuse a visibility decision, camera, gate or child list.
    struct Node {
        CDmeDag *dag;
        CBatchParticle *particle;
        CDmeGameModel *model;
        CDmeGameSprite *sprite;
        CDmeProjectedLight *light;
        CDmAttribute *camera,*viewModel;
        int gateId=-1;
        unsigned targetGen=0;
        explicit Node(CDmeDag *d,int g=-1,unsigned gen=0):dag(d),particle(CastElement<CBatchParticle>(d)),
            model(CastElement<CDmeGameModel>(d)),sprite(CastElement<CDmeGameSprite>(d)),
            light(CastElement<CDmeProjectedLight>(d)),camera(d->GetAttribute("firstPersonCamera",AT_ELEMENT)),
            viewModel(d->GetAttribute("renderWithFirstPersonCamera",AT_BOOL)),
            gateId(g),targetGen(gen){}
    };
    std::vector<Node> nodes;
    size_t cursor=0;
    Node node(CDmeDag *dag){
        if(!enabled)return Node(dag);
        if(cursor==nodes.size())nodes.emplace_back(dag,findTarget(dag),targetGen);
        auto &slot=nodes[cursor++];
        if(slot.dag!=dag)slot=Node(dag,findTarget(dag),targetGen);
        else if(slot.targetGen!=targetGen){
            slot.gateId=findTarget(dag);
            slot.targetGen=targetGen;
        }
        return slot; // copy before recursion can grow the vector
    }
    unsigned serial=0;
    bool enabled=false;
    void resetWindow(){
        hasWindow=false;pruneChannels=false;classified=false;
        minOffset=maxOffset=0;planSerial=0;
        attrWriters.clear();
    }
    void reset(bool begin){
        clips.clear();slots.clear();entries.clear();
        targetIds.clear();controlledStamp.clear();liveStamp.clear();triggerStamp.clear();heldStamp.clear();
        exprTimeAttrs.clear();targetGen=0;
        nodes.clear();cursor=0;serial=0;enabled=begin;
        resetWindow();
    }
    const Clip &bind(CDmeChannelsClip *c){
        auto inserted=clips.try_emplace(c);
        auto &clip=inserted.first->second;
        if(!inserted.second)return clip;
        clip.clocks.reserve(c->m_Channels.Count());
        for(int i=0;i<c->m_Channels.Count();++i){
            auto ch=c->m_Channels[i];
            if(!ch || ch->GetMode()==CM_OFF)continue;
            auto *target=ch->GetToElement();
            if(!target)continue;
            auto slot=slots.try_emplace(ch,entries.size());
            if(slot.second){
                ChannelEntry entry;
                entry.channel=ch;
                entries.push_back(entry);
            }
            clip.clocks.push_back({ch,slot.first->second});
            if(ch->GetMode()!=CM_PLAY)continue;
            auto field=ch->GetValueString("toAttribute");
            if(!strcmp(field,"visible")){
                clip.gates.push_back({Gate::Visible,ensureTarget(target),ch,target,nullptr,nullptr,nullptr});
            }else if(!strcmp(field,"simulating")){
                auto *particle=CastElement<CBatchParticle>(target);
                const CDmeTypedLogLayer<bool> *boolLayer=nullptr;
                if(particle){
                    if(auto *log=ch->GetValueElement<CDmeTypedLog<bool>>("log")){
                        if(log->GetNumLayers()==1 && log->GetLayer(0) && !log->GetLayer(0)->IsCompressed())
                            boolLayer=log->GetLayer(0);
                    }
                }
                clip.gates.push_back({Gate::Simulating,ensureTarget(target),ch,target,particle,boolLayer,nullptr});
            }else if(!strcmp(field,"active")){
                if(CastElement<CBatchTemp>(target)){
                    auto *typedLog=ch->GetValueElement<CDmeTypedLog<bool>>("log");
                    clip.gates.push_back({Gate::Active,ensureTarget(target),ch,target,nullptr,nullptr,typedLog});
                }
            }
        }
        return clip;
    }
    void setExpressionTime(CDmeFilmClip *film,DmeTime_t nominal){
        auto ins=exprTimeAttrs.try_emplace(film);
        auto &attrs=ins.first->second;
        if(ins.second){
            auto collect=[&](CDmaElementArray<CDmeOperator> &ops){
                for(int i=0;i<ops.Count();++i)if(auto expr=CastElement<CDmeExpressionOperator>(ops[i])){
                    auto attr=expr->GetAttribute("time");
                    if(!attr){
                        attr=expr->AddAttribute("time",AT_FLOAT);
                        if(attr)attr->AddFlag(FATTRIB_DONTSAVE);
                    }
                    if(attr && attr->GetType()==AT_FLOAT)attrs.push_back(attr);
                }
            };
            collect(film->GetOperators());
            auto &sets=film->GetAnimationSets();
            for(int i=0;i<sets.Count();++i)if(sets[i])collect(sets[i]->GetOperators());
        }
        const float seconds=nominal.GetSeconds();
        for(auto *attr:attrs)attr->SetValue(seconds);
    }
};
struct Host {
    ShutterBindings bindings;
    OperatorPlan operatorPlan;
    bool tier=false,dc=false,di=false,fc=false,fi=false;
    DmFileId_t file=DMFILEID_INVALID;
    CDmElement *root=nullptr;
    CDmeFilmClip *film=nullptr;
    double fps=24;
    int count=0;
    std::vector<CDmeGameModel*> models,workModels;
    std::vector<CDmeGameSprite*> sprites,workSprites;
    bool splitViews=false;
    std::vector<CDmeProjectedLight*> lights;
    std::vector<CDmeChannel*> passes,channels;
    std::vector<CDmeDag*> events,particles;
    std::unordered_set<CDmElement*> controlled,live,trigger,held;
    std::unordered_set<CDmeChannel*> timed;
    std::vector<CDmeFilmClip*> owners;
    std::unordered_set<CDmeClip*> path;
    void close(){
        bindings.reset(false);
        operatorPlan.reset();
        models.clear();workModels.clear();sprites.clear();workSprites.clear();splitViews=false;
        lights.clear();passes.clear();channels.clear();timed.clear();owners.clear();path.clear();
        events.clear();particles.clear();controlled.clear();live.clear();trigger.clear();held.clear();
        root=nullptr;film=nullptr;count=0;fps=24;
        if(file!=DMFILEID_INVALID) g_pDataModel->RemoveFileId(file);
        file=DMFILEID_INVALID;
    }
    bool visit(CDmeDag *dag,int depth,CDmeCamera *camera,bool reuse,CDmeCamera *firstPerson=nullptr,bool viewModel=false){
        if(depth>256) return false;
        if(!dag || !dag->IsVisible()) return true;
        auto node=bindings.node(dag);
        if(reuse){
            const int id=node.gateId;
            const unsigned ser=bindings.serial;
            if(id>=0 && bindings.controlledStamp[id]==ser && bindings.liveStamp[id]!=ser) return true;
            if(id>=0 && bindings.triggerStamp[id]==ser) events.push_back(dag);
            if(auto* p=node.particle){
                const bool isHeld=id>=0 && bindings.heldStamp[id]==ser;
                if(p->GetValue<bool>("simulating") || isHeld){
                    if(p->GetValue<bool>("simulating"))p->stop=INT_MAX;
                    particles.push_back(p);
                }
            }
        }else{
            if(controlled.count(dag) && !live.count(dag)) return true;
            if(trigger.count(dag)) events.push_back(dag);
            if(auto* p=node.particle)
                if(p->GetValue<bool>("simulating") || held.count(p)){
                    if(p->GetValue<bool>("simulating"))p->stop=INT_MAX;
                    particles.push_back(p);
                }
        }
        // Recording stores the first-person camera on the player DAG and
        // the view/world choice on each subgroup. Inherit them by value so
        // a sibling player cannot inherit the previous player's camera.
        if(node.camera)if(auto owner=node.camera->GetValueElement<CDmeCamera>())firstPerson=owner;
        if(node.viewModel)viewModel=node.viewModel->GetValue<bool>();
        auto puppet=[&](auto *p,auto &scene,auto &work){
            bool firstPersonView=firstPerson && firstPerson==camera;
            if(firstPersonView)splitViews=true;
            if(viewModel==firstPersonView)scene.push_back(p);
            if(!viewModel)work.push_back(p);
        };
        if(auto* p=node.model)puppet(p,models,workModels);
        if(auto* p=node.sprite)puppet(p,sprites,workSprites);
        if(auto* p=node.light) lights.push_back(p);
        for(int i=0;i<dag->GetChildCount();++i)
            if(!visit(dag->GetChild(i),depth+1,camera,reuse,firstPerson,viewModel)) return false;
        return true;
    }
    bool start(CreateInterfaceFn factory){
        if(!factory || !factory(FILESYSTEM_INTERFACE_VERSION,nullptr)) return false;
        ConnectTier1Libraries(&factory,1);
        ConnectTier2Libraries(&factory,1);
        tier=true;
        if(!g_pFullFileSystem) return false;
        if(!(dc=g_pDataModel->Connect(factory))) return false;
        if(!(di=g_pDataModel->Init()==INIT_OK)) return false;
        if(!(fc=g_pDmElementFramework->Connect(factory))) return false;
        if(!(fi=g_pDmElementFramework->Init()==INIT_OK)) return false;
        if(!g_pDataModel->FindFormatUpdater("sfm_session")) g_pDataModel->AddFormatUpdater(&session);
        g_pDataModel->OnlyCreateUntypedElements(false);
        InstallDmElementFactories();
        return g_pDataModel->HasElementFactory("DmeCamera") &&
               g_pDataModel->HasElementFactory("DmeProjectedLight") &&
               g_pDataModel->HasElementFactory("DmePackColorOperator") &&
               g_pDataModel->HasElementFactory("DmeTransformControl") &&
               g_pDataModel->HasElementFactory("DmeExpressionOperator") &&
               g_pDataModel->HasElementFactory("DmeConnectionOperator") &&
               g_pDataModel->HasElementFactory("DmeAttributeReference");
    }
    ~Host(){
        close();
        if(fi) g_pDmElementFramework->Shutdown();
        if(di) g_pDataModel->Shutdown();
        if(fc) g_pDmElementFramework->Disconnect();
        if(dc) g_pDataModel->Disconnect();
        if(tier){DisconnectTier2Libraries();DisconnectTier1Libraries();}
    }
};
Host* active=nullptr;

// SetPivotOffset edits a transient, control-local vector. x64 script edits
// also save it on the control so replaying the DMX restores the orbit center
// without translating the actual light, or resetting live edits on each seek.
static void RestoreControlPivots(CDmeFilmClip *film){
    auto track=film->GetFilmTrack();
    for(int i=0;i<(track?track->GetClipCount():1);++i){
        auto shot=track?CastElement<CDmeFilmClip>(track->GetClip(i)):film;
        if(!shot)continue;
        auto &sets=shot->GetAnimationSets();
        for(int j=0;j<sets.Count();++j)if(sets[j]){
            auto &controls=sets[j]->GetControls();
            for(int k=0;k<controls.Count();++k){
                auto control=CastElement<CDmeTransformControl>(controls[k]);
                if(!control || !control->HasAttribute("pivotOffset",AT_VECTOR3))continue;
                auto offset=control->GetValue<Vector>("pivotOffset");
                if(offset.IsValid())control->SetPivotOffset(offset);
            }
        }
    }
}
} // namespace

bool SfmMovieInit(CreateInterfaceFn factory) {
    if(active) return false;
    auto h=new Host();
    if(!h->start(factory)){delete h;return false;}
    active=h;
    return true;
}
void SfmMovieClose(){
    if(active)active->close();
}
void SfmMovieShutdown(){
    delete active;
    active=nullptr;
}
static const char *movieOpenError="";
const char *SfmMovieOpenError(){return movieOpenError;}
bool SfmMovieOpen(const char *filename,char *mapname,int size){
    movieOpenError="";
    if(!active || !filename || !mapname || size<1){
        movieOpenError="invalid DMX open request or host not initialized";
        return false;
    }
    mapname[0]=0;
    Host &h=*active;
    h.close();
    auto fail=[&](const char *reason){movieOpenError=reason;h.close();return false;};
    h.file=g_pDataModel->RestoreFromFile(filename,nullptr,nullptr,&h.root);
    if(h.file==DMFILEID_INVALID || !h.root)return fail("data model could not restore the DMX root");
    h.film=h.root->GetValueElement<CDmeFilmClip>("activeClip");
    if(!h.film)return fail("active film clip is missing");
    const char *map=h.film->GetValueString("mapname");
    if(!map || strlen(map)>=size_t(size))return fail("DMX map name does not fit the native map buffer");
    auto* settings=h.root->GetValueElement<CDmElement>("settings");
    auto* render=settings ? settings->GetValueElement<CDmElement>("renderSettings") : nullptr;
    h.fps=render && render->HasAttribute("frameRate") ? render->GetValue<float>("frameRate") : 24;
    if(!std::isfinite(h.fps) || h.fps<=0 || h.fps>10000)return fail("invalid session frame rate");
    h.count=int(std::ceil(h.film->GetDuration().GetTenthsOfMS()*h.fps/10000.0));
    if(h.count<=0)return fail("session has no playable frames");
    RestoreControlPivots(h.film);
    memcpy(mapname,map,strlen(map)+1);
    return true;
}
void SfmMovieWorkModels(SfmMovieFrame *view){
    if(!view || !active || !active->splitViews)return;
    view->models=active->workModels.data();
    view->modelCount=int(active->workModels.size());
    view->sprites=active->workSprites.data();
    view->spriteCount=int(active->workSprites.size());
}
void SfmMovieGroup(bool begin,bool cacheOperators){
    if(active){
        active->bindings.reset(begin);
        active->operatorPlan.reset();
        active->operatorPlan.enabled=begin && cacheOperators;
    }
}
void SfmMovieShutterWindow(int minOffset,int maxOffset,bool pruneChannels){
    if(!active)return;
    auto &b=active->bindings;
    b.hasWindow=b.enabled && pruneChannels && minOffset<=maxOffset;
    b.pruneChannels=pruneChannels;
    b.minOffset=minOffset;
    b.maxOffset=maxOffset;
    b.classified=false;
    b.planSerial=active->operatorPlan.serial;
    b.attrWriters.clear();
    for(auto &e:b.entries){
        e.classifyStamp=0;
        e.placements=0;
        e.isConstant=false;
    }
}
static bool SampleMovieFrame(int frame,int offset,CDmeFilmClip *center,SfmMovieFrame *out,
                             int previewFrom=-1,CDmeFilmClip *previousShot=nullptr,bool triggerOnDeactivate=false,
                             const void *edgeClip=nullptr,int edgeGlobal=0,int edgeMedia=0) {
    if(!out) return false;
    *out={};
    if(!active || !active->film || frame<0 || frame>=active->count) return false;
    // Channel playback writes sampled attributes, not interactive edits.
    // Restore the caller's undo policy on every return path.
    CDisableUndoScopeGuard playback;
    Host &h=*active;
    h.models.clear(); h.workModels.clear(); h.sprites.clear(); h.workSprites.clear(); h.splitViews=false; h.lights.clear(); h.passes.clear();
    out->frame=frame;out->frameCount=h.count;out->fps=h.fps;
    out->root=h.root;out->film=h.film;
    out->globalTicks=edgeClip?edgeGlobal:int(std::llround(frame*10000.0/h.fps));
    auto parentTime=h.film->ToChildMediaTime(h.film->GetStartTime()+DmeTime_t(out->globalTicks));
    if(h.film->IsMute())return true;
    auto *filmGroup=h.film->GetFilmTrackGroup();
    auto *filmTrack=h.film->GetFilmTrack();
    if(filmTrack && !filmTrack->IsMute() && (!filmGroup || !filmGroup->IsMute())){
        if(edgeClip){
            for(int i=0;i<filmTrack->GetClipCount();++i){
                auto clip=CastElement<CDmeFilmClip>(filmTrack->GetClip(i));
                if(clip && static_cast<CDmeClip*>(clip)==edgeClip){out->shot=clip;break;}
            }
        }else out->shot=CastElement<CDmeFilmClip>(filmTrack->FindFilmClipAtTime(parentTime));
        if(out->shot && out->shot->IsMute())out->shot=nullptr;
    }
    // When a shot itself is the active sequence its clock already
    // converted global time. Do not descend into the same clip again.
    if(!filmTrack)out->shot=h.film;
    auto *shot=out->shot;
    if(center && center!=shot)return false;
    auto computeSampleTime=[&](int off){
        if(!off)return parentTime;
        auto t=h.film->ToChildMediaTime(h.film->GetStartTime()+DmeTime_t(out->globalTicks)+DmeTime_t(off));
        if(shot && shot!=h.film){
            if(t<shot->GetStartTime())t=shot->GetStartTime();
            if(t>=shot->GetEndTime())t=shot->GetEndTime()-DmeTime_t(1);
        }
        return t;
    };
    auto sampleTime=computeSampleTime(offset);
    if(shot==h.film)out->shotTicks=sampleTime.GetTenthsOfMS();
    auto &pass=h.passes;
    auto &channels=h.channels;
    auto &timed=h.timed;
    auto &owners=h.owners;
    auto &path=h.path;
    channels.clear();timed.clear();owners.clear();path.clear();
    h.events.clear();h.particles.clear();
    auto movieTick=[&](int f){
        return h.film->ToChildMediaTime(h.film->GetStartTime()+DmeTime_t(int(std::llround(f*10000.0/h.fps))));
    };
    // SetClipRenderTime collects the owner's channels before recursing. A
    // channel may be placed more than once. Resolve its clock across every
    // placement before playing it once, including samples outside the clip.
    auto &bindings=h.bindings;
    const bool reuse=bindings.enabled && center && !edgeClip && previewFrom<0;
    if(reuse){++bindings.serial;channels.reserve(bindings.entries.size());}
    else{h.controlled.clear();h.live.clear();h.trigger.clear();h.held.clear();}
    const bool classify=reuse && bindings.hasWindow && !bindings.classified;
    const DmeTime_t sampleTimeMin=classify?computeSampleTime(bindings.minOffset):sampleTime;
    const DmeTime_t sampleTimeMax=classify?computeSampleTime(bindings.maxOffset):sampleTime;
    unsigned skippedChannels=0;
    auto collect=[&](auto &self,CDmeClip *owner,DmeTime_t nominal,DmeTime_t time,DmeTime_t timeMin,DmeTime_t timeMax,
                     DmeTime_t previous,bool preview)->void{
        if(!owner || owner->IsMute() || path.size()>=128 || !path.insert(owner).second)return;
        for(int g=0;g<owner->GetTrackGroupCount();++g){
            auto group=owner->GetTrackGroup(g);
            if(!group || group->IsMute())continue;
            for(int t=0;t<group->GetTrackCount();++t){
                auto track=group->GetTrack(t);
                if(!track || track->IsMute())continue;
                for(int i=0;i<track->GetClipCount();++i){
                    auto c=CastElement<CDmeChannelsClip>(track->GetClip(i));
                    if(!c || c->IsMute())continue;
                    bool inside=time>=c->GetStartTime() && time<c->GetEndTime();
                    auto bound=reuse?&bindings.bind(c):nullptr;
                    if(bound){
                        const unsigned ser=bindings.serial;
                        for(const auto &gGate:bound->gates){
                            if(gGate.kind==ShutterBindings::Gate::Visible){
                                bindings.controlledStamp[gGate.targetId]=ser;
                                if(inside)bindings.liveStamp[gGate.targetId]=ser;
                            }else if(gGate.kind==ShutterBindings::Gate::Simulating){
                                bindings.controlledStamp[gGate.targetId]=ser;
                                if(inside){
                                    bindings.liveStamp[gGate.targetId]=ser;
                                    if(auto *p=gGate.particle){
                                        p->age=(time-c->GetStartTime()).GetSeconds();
                                        p->stop=gGate.boolLayer
                                            ?ParticleStopLayer(gGate.boolLayer,c,c->ToChildMediaTime(time))
                                            :ParticleStop(gGate.channel,c,c->ToChildMediaTime(time));
                                        if(p->stop!=INT_MAX)bindings.heldStamp[gGate.targetId]=ser;
                                        else bindings.heldStamp[gGate.targetId]=0;
                                    }
                                }
                            }else if(!edgeClip){
                                if(preview){
                                    if(gGate.typedLog){
                                        auto activeAt=[&](DmeTime_t tick){
                                            return tick>=c->GetStartTime() && gGate.typedLog->GetValue(c->ToChildMediaTime(tick));
                                        };
                                        if(activeAt(previous)!=activeAt(time) && (activeAt(time) || triggerOnDeactivate))
                                            bindings.triggerStamp[gGate.targetId]=ser;
                                    }
                                }else{
                                    auto onset=c->GetStartTime()+DmeTime_t(1);
                                    if(previous<onset && onset<=time)bindings.triggerStamp[gGate.targetId]=ser;
                                }
                            }
                        }
                    }else{
                        // A recording may end between two exported frames. Don't leave
                        // its last visible body on screen alongside the next take.
                        for(int k=0;k<c->m_Channels.Count();++k){
                            auto* ch=c->m_Channels[k];
                            if(!ch || ch->GetMode()!=CM_PLAY) continue;
                            auto* target=ch->GetToElement();
                            if(!target) continue;
                            const char* attr=ch->GetValueString("toAttribute");
                            if(!strcmp(attr,"visible") || !strcmp(attr,"simulating")){
                                h.controlled.insert(target);
                                if(inside){
                                    h.live.insert(target);
                                    if(!strcmp(attr,"simulating"))
                                        if(auto* p=CastElement<CBatchParticle>(target)){
                                            p->age=(time-c->GetStartTime()).GetSeconds();
                                            p->stop=ParticleStop(ch,c,c->ToChildMediaTime(time));
                                            if(p->stop!=INT_MAX)h.held.insert(p);
                                            else h.held.erase(p);
                                        }
                                }
                            }else if(!edgeClip && !strcmp(attr,"active") && CastElement<CBatchTemp>(target)){
                                if(preview){
                                    auto log=ch->GetValueElement<CDmeTypedLog<bool>>("log");
                                    if(log){
                                        auto activeAt=[&](DmeTime_t tick){
                                            return tick>=c->GetStartTime() && log->GetValue(c->ToChildMediaTime(tick));
                                        };
                                        const bool was=activeAt(previous),now=activeAt(time);
                                        if(was!=now && (now || triggerOnDeactivate))h.trigger.insert(target);
                                    }
                                }else{
                                    auto onset=c->GetStartTime()+DmeTime_t(1);
                                    if(previous<onset && onset<=time)h.trigger.insert(target);
                                }
                            }
                        }
                    }
                    auto local=c->ToChildMediaTime(time,false);
                    auto start=c->GetStartInChildMediaTime(),end=c->GetEndInChildMediaTime();
                    if(bound){
                        DmeTime_t clampedMin{},clampedMax{};
                        if(classify){
                            auto clampRange=[&](DmeTime_t v){return v<start?start:(v>=end?end:v);};
                            auto cMin=clampRange(c->ToChildMediaTime(timeMin,false));
                            auto cMax=clampRange(c->ToChildMediaTime(timeMax,false));
                            clampedMin=MIN(cMin,cMax);
                            clampedMax=MAX(cMin,cMax);
                        }
                        for(auto &clock:bound->clocks){
                            auto &entry=bindings.entries[clock.slot];
                            auto ch=clock.channel;
                            if(bindings.classified && entry.isConstant && ch->GetMode()==CM_PLAY){
                                ++skippedChannels;
                                continue;
                            }
                            if(entry.stamp!=bindings.serial){
                                entry.stamp=bindings.serial;
                                ch->ClearTimeMetric();
                                channels.push_back(ch);
                                if(classify){
                                    entry.classifyStamp=bindings.serial;
                                    entry.placements=1;
                                    entry.minTime=clampedMin;
                                    entry.maxTime=clampedMax;
                                }
                            }else if(classify){
                                ++entry.placements;
                            }
                            ch->SetCurrentTime(local,start,end);
                        }
                        continue;
                    }
                    for(int k=0;k<c->m_Channels.Count();++k){
                        auto ch=c->m_Channels[k];
                        if(!ch || !ch->GetToElement() || ch->GetMode()==CM_OFF)continue;
                        if(timed.insert(ch).second){
                            ch->ClearTimeMetric();
                            channels.push_back(ch);
                        }
                        ch->SetCurrentTime(local,start,end);
                    }
                }
            }
        }
        if(auto film=CastElement<CDmeFilmClip>(owner)){
            owners.push_back(film);
            if(reuse)bindings.setExpressionTime(film,nominal);
            else SetExpressionTime(film,nominal);
        }
        auto descend=[&](CDmeClip *child){
            if(!child || child->IsMute())return;
            const bool direct=owner==h.film && child==shot;
            const bool interactive=preview && (!direct || previousShot==shot);
            auto prior=direct && !interactive?movieTick(frame-1):previous;
            auto from=prior<child->GetStartTime()?child->GetStartInChildMediaTime()-DmeTime_t(1):child->ToChildMediaTime(prior);
            auto local=direct && edgeClip?DmeTime_t(edgeMedia):child->ToChildMediaTime(time);
            auto localMin=classify?(direct && edgeClip?DmeTime_t(edgeMedia):child->ToChildMediaTime(timeMin)):local;
            auto localMax=classify?(direct && edgeClip?DmeTime_t(edgeMedia):child->ToChildMediaTime(timeMax)):local;
            if(direct)out->shotTicks=local.GetTenthsOfMS();
            self(self,child,direct && edgeClip?local:child->ToChildMediaTime(nominal),local,localMin,localMax,from,interactive);
        };
        auto picture=owner->GetFilmTrackGroup();
        if(!picture || !picture->IsMute()){
            if(owner==h.film){if(shot!=h.film)descend(shot);}
            else if(auto track=owner->GetFilmTrack())
                if(!track->IsMute())descend(track->FindFilmClipAtTime(nominal));
            for(int i=0;i<owner->GetTrackGroupCount();++i){
                auto group=owner->GetTrackGroup(i);
                if(!group || group==picture || group->IsMute())continue;
                CUtlVector<CDmeClip*> children;
                group->FindClipsAtTime(DMECLIP_UNKNOWN,nominal,DMESKIP_MUTED,children);
                for(int j=0;j<children.Count();++j)descend(children[j]);
            }
        }
        path.erase(owner);
    };
    collect(collect,h.film,parentTime,sampleTime,sampleTimeMin,sampleTimeMax,movieTick(previewFrom>=0?previewFrom:frame-1),previewFrom>=0);
    if(RenderProfile::sampling && skippedChannels)
        RenderProfile::add(RenderProfile::SkippedChannels,skippedChannels);
    int played=0;
    // Play channels have no input edges. The dependency graph reverses
    // independent roots, so a movie writer wins ties over a shot writer.
    // Keep playback ahead of rigs whose implicit inputs are not enumerated.
    {
        RenderProfile::Scope playback(RenderProfile::Channels,RenderProfile::sampling);
        for(auto it=channels.rbegin();it!=channels.rend();++it)
            if((*it)->GetMode()==CM_PLAY){(*it)->Play();++played;}
        for(auto channel:channels)if(channel->GetMode()==CM_PASS)pass.push_back(channel);
    }
    EvaluateShotOperators(owners,pass,reuse?&h.operatorPlan:nullptr);
    if(reuse && bindings.classified && bindings.planSerial!=h.operatorPlan.serial){
        bindings.classified=false;
        for(auto &e:bindings.entries)e.isConstant=false;
    }
    if(classify && !h.operatorPlan.hadCycle){
        auto &writers=bindings.attrWriters;
        writers.clear();
        for(auto *ch:channels){
            if(ch->GetMode()!=CM_PLAY)continue;
            if(CDmAttribute *toAttr=ch->GetToAttribute())++writers[toAttr];
        }
        for(auto &e:bindings.entries){
            e.isConstant=false;
            if(e.classifyStamp!=bindings.serial || e.placements!=1)continue;
            auto *ch=e.channel;
            if(!ch || ch->GetMode()!=CM_PLAY)continue;
            CDmAttribute *toAttr=ch->GetToAttribute();
            if(!toAttr || writers[toAttr]!=1)continue;
            if(h.operatorPlan.outputAttrs.find(toAttr)!=h.operatorPlan.outputAttrs.end())continue;
            if(IsChannelConstantInRange(ch,e.minTime,e.maxTime))e.isConstant=true;
        }
        bindings.planSerial=h.operatorPlan.serial;
        bindings.classified=true;
    }
    if(shot){
        RenderProfile::Scope visit(RenderProfile::Walk,RenderProfile::sampling);
        bindings.cursor=0;
        out->camera=shot->GetCamera();
        if(!h.visit(shot->GetScene(false),0,out->camera,reuse))return false;
    }
    out->events=h.events.data(); out->eventCount=int(h.events.size());
    out->particles=h.particles.data(); out->particleCount=int(h.particles.size());
    out->sprites=h.sprites.data();out->spriteCount=int(h.sprites.size());
    out->models=h.models.data();
    out->modelCount=int(h.models.size());
    out->lights=h.lights.data();
    out->lightCount=int(h.lights.size());
    out->playChannels=played;
    out->passChannels=int(pass.size());
    return true;
}

bool SfmMovieEdge(int frame,const void *clip,int globalTicks,int mediaTicks,SfmMovieFrame *out){
    return clip && SampleMovieFrame(frame,0,nullptr,out,-1,nullptr,false,clip,globalTicks,mediaTicks);
}
bool SfmMovieEvaluate(int frame,SfmMovieFrame *out){
    return SampleMovieFrame(frame,0,nullptr,out);
}
bool SfmMovieSample(int frame,int offset,CDmeFilmClip *center,SfmMovieFrame *out){
    return SampleMovieFrame(frame,offset,center,out);
}
bool SfmMoviePreview(int frame,int previousFrame,CDmeFilmClip *previousShot,
                     bool triggerOnDeactivate,SfmMovieFrame *out){
    return SampleMovieFrame(frame,0,nullptr,out,previousFrame,previousShot,triggerOnDeactivate);
}
