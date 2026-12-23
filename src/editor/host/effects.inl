#include "toolframework/itoolentity.h"
#include "toolframework/isfmmovieeffects.h"
#include "tier1/KeyValues.h"
#include "movieobjects/dmedag.h"
#include "movieobjects/dmetransform.h"
#include "movie_particles.h"
#include <map>
#include <vector>

static void ReplayTemp(IClientTools *tools,CDmeDag *dag,int seed=0){
    KeyValues::AutoDelete kv(new KeyValues("TempEntity"));
    for(auto *a=dag->FirstAttribute();a;a=a->NextAttribute()){
        if(a->IsStandard() || a->IsFlagSet(FATTRIB_EXTERNAL))continue;
        auto name=a->GetName();
        switch(a->GetType()){
        case AT_FLOAT: kv->SetFloat(name,a->GetValue<float>());break;
        case AT_INT: kv->SetInt(name,a->GetValue<int>());break;
        case AT_COLOR: kv->SetColor(name,a->GetValue<Color>());break;
        case AT_STRING: kv->SetString(name,a->GetValueString());break;
        }
    }
    matrix3x4_t world;
    dag->GetAbsTransform(world);
    const char* names[]={"origin","start","forcepos","normal","direction","size","vel","force","angles"};
    for(int i=0;i<9;++i){
        char key[3][24];
        for(int k=0;k<3;++k)sprintf(key[k],"%s%c",names[i],'x'+k);
        if(!dag->HasAttribute(key[0])) continue;
        Vector v(kv->GetFloat(key[0]),kv->GetFloat(key[1]),kv->GetFloat(key[2])),out;
        if(i<3)VectorTransform(v,world,out);
        else if(i<8)VectorRotate(v,world,out);
        else{
            QAngle a=TransformAnglesToWorldSpace(QAngle(v.x,v.y,v.z),world);
            out.Init(a.x,a.y,a.z);
        }
        for(int k=0;k<3;++k)kv->SetFloat(key[k],out[k]);
    }
    if(seed)kv->SetInt("sfmReplaySeed",seed);
    tools->TriggerTempEntity(kv);
}

#include "particle_history.inl"

struct MovieEffects {
    IMovieParticles *bridge=nullptr;
    IMovieParticleInstances *definitions=nullptr;
    ISfmMovieEffects *replay=nullptr;
    struct System {
        void *token=nullptr;
        int tick=0,start=0,seed=0,stop=INT_MAX;
        int failedFrame=-1;
        bool emitting=false;
        // Built from a shortened, coarser history while scrubbing. Rebuilt at
        // full quality once the playhead settles (retail
        // m_bIsFullRecomputationRequired).
        bool coarse=false;
        std::string type;
        std::vector<matrix3x4_t> points;
    };
    std::map<DmElementHandle_t,System> systems;
    int last=-1; // events are frame-based, particles use shot-local ticks
    int frameNumber=0;
    CDmeFilmClip *shot=nullptr;
    bool fullHistory=false;
    // Retail CDmeGameParticleSystem::Simulate caps all scrub simulation in
    // one frame at 100 ms. The viewport frame also renders inside that
    // interval, so the history replay here gets a smaller share.
    static constexpr double ScrubBudgetSeconds=0.045;
    bool coarse() const {
        for(const auto &entry:systems)if(entry.second.coarse)return true;
        return false;
    }
#ifdef SFM_QT_EDITOR
    IMovieParticleBounds *boundsBridge=nullptr;
    // The connected instance, for the sfm_draw_particlesystem_bbox pass in capture.inl.
    static MovieEffects *&live(){static MovieEffects *instance=nullptr;return instance;}
    ~MovieEffects(){if(live()==this){live()=nullptr;qtParticleWorldBounds=nullptr;}}
    bool inGame=false,forcedRate=false;
    float previousRate=0;
    bool particleBounds(void *dag,float *mins,float *maxs) const {
        if(!boundsBridge || !dag)return false;
        auto entry=systems.find(static_cast<CDmeDag*>(dag)->GetHandle());
        return entry!=systems.end() && entry->second.token && boundsBridge->GetWorldBounds(entry->second.token,mins,maxs);
    }
    void releaseRate(){
        if(forcedRate)if(auto cv=g_pCVar->FindVar("host_framerate"))cv->SetValue(previousRate);
        forcedRate=false;
    }
#endif
    void drop(System &p){
        if(p.token)bridge->Release(p.token);
        p.token=nullptr;
    }
    void rewind(){
        for(auto &entry:systems)drop(entry.second);
        systems.clear();
    }
    void endReplay(){
        if(replay)replay->Reset();
        replay=nullptr;
    }
    static void keepDecalsOnly(CreateInterfaceFn factory){
        if(auto events=static_cast<ISfmMovieEffects*>(factory(SFM_MOVIE_EFFECTS,nullptr)))events->KeepDecalsOnly();
    }
    void clear(){
        endReplay();
        rewind();last=-1;shot=nullptr;bridge=nullptr;
#ifdef SFM_QT_EDITOR
        boundsBridge=nullptr;
        if(live()==this){live()=nullptr;qtParticleWorldBounds=nullptr;}
        releaseRate();
#endif
    }
    void warnParticle(CDmeDag *dag,const char *reason){
        const char *source=dag->GetValueString("particleSystemFile");
        const char *type=dag->GetValueString("particleSystemType");
        const auto key=std::string(source?source:"")+"/"+(type?type:"");
        if(MovieAssetWarnings().first(shot?int(shot->GetHandle()):-1,int(dag->GetHandle()),reason,key.c_str()))
            MovieWarning("[SFM particle] '%s', effect '%s', PCF '%s', shot '%s', frame %d: %s",
                dag->GetName(),type?type:"",source?source:"",shot?shot->GetName():"",frameNumber,reason);
    }
    bool connect(CreateInterfaceFn factory,IClientTools *tools,double fps){
        if(bridge)return true;
        bridge=static_cast<IMovieParticles*>(factory(SFM_MOVIE_PARTICLES,nullptr));
        if(!bridge)return false;
        definitions=static_cast<IMovieParticleInstances*>(factory(SFM_PARTICLE_INSTANCES,nullptr));
#ifdef SFM_QT_EDITOR
        boundsBridge=static_cast<IMovieParticleBounds*>(factory(SFM_PARTICLE_BOUNDS,nullptr));
        live()=this;
        qtParticleWorldBounds=[](void *dag,float *mins,float *maxs){
            return live() && live()->particleBounds(dag,mins,maxs);
        };
        if(!inGame)if(auto cv=g_pCVar->FindVar("host_framerate")){
            previousRate=cv->GetFloat();forcedRate=true;cv->SetValue(float(fps));
        }
#else
        tools->EnableParticleSystems(true);
        if(auto cv=g_pCVar->FindVar("host_framerate"))cv->SetValue(float(fps));
#endif
        return true;
    }
    void step(CDmeDag *dag,System &p,int time){
        if(p.failedFrame==frameNumber)return;
        // Advance *to* the freeze key, then retain the client collection
        // unchanged, even if later emission or transform keys change.
        if(time>p.stop || (p.token && p.tick==p.stop))return;
        if(time!=p.stop && !dag->GetValue<bool>("simulating")){drop(p);p.tick=time;return;}
        bool emit=dag->GetValue<bool>("emitting");
        if(p.token && emit && !p.emitting)drop(p);
        if(p.token && time==p.tick && p.emitting==emit)return;
        CDmrElementArrayConst<CDmeTransform> cp(dag,"controlPoints");
        p.points.resize(cp.Count());
        matrix3x4_t world;dag->GetAbsTransform(world);
        for(int k=0;k<cp.Count();++k){
            if(cp[k]){
                auto node=cp[k]->GetDag();
                if(node && node->GetOverrideParent()){
                    matrix3x4_t absolute,inv;
                    node->GetAbsTransform(absolute);MatrixInvert(world,inv);
                    ConcatTransforms(inv,absolute,p.points[k]);
                }else cp[k]->GetTransform(p.points[k]);
            }
            else SetIdentityMatrix(p.points[k]);
        }
        if(!p.token){
#ifdef SFM_QT_EDITOR
            const void *id=nullptr,*data=nullptr;
            int size=0;
            if(QtParticleData(int(dag->GetHandle()),&dag->GetId(),id,data,size)){
                if(!definitions){warnParticle(dag,"embedded effect needs the native instance interface");return;}
                p.token=definitions->CreateInstance(id,data,size,p.seed);
                if(!p.token){warnParticle(dag,"embedded effect definition or collection rejected");return;}
            }else
#endif
            if(!p.type.empty())p.token=bridge->Create(p.type.c_str(),p.seed);
            if(!p.token){
                // A missing definition cannot be recovered by stepping through
                // the same history at 66 Hz for every shutter sample.
                p.failedFrame=frameNumber;
                warnParticle(dag,p.type.empty()?"particle effect has no name":"named particle collection unavailable");
                return;
            }
            p.emitting=true;
            bridge->Step(p.token,world,p.points.data(),cp.Count(),0.f,true);
        }
        float dt=(time-p.tick)*.0001f*dag->GetValue<float>("simulationTimeScale",1.f);
        if(dt>0 && std::isfinite(dt))
            bridge->Step(p.token,world,p.points.data(),cp.Count(),dt,p.emitting);
        if(!emit && p.emitting)bridge->Step(p.token,world,p.points.data(),cp.Count(),0.f,false);
        p.tick=time;p.emitting=emit;
    }
    bool simulate(CreateInterfaceFn factory,IClientTools *tools,const SfmMovieFrame &s,bool offline,bool scrubbing=false){
        // Beginning an offline render must not inherit a truncated scrub
        // history, even if it starts one frame after the current preview.
        if(shot!=s.shot || (offline && !fullHistory)){rewind();shot=s.shot;}
        frameNumber=s.frame;
        fullHistory=offline;
        if(!s.particleCount){if(!systems.empty())rewind();return true;}
        if(!connect(factory,tools,s.fps))return false;
        int now=s.shotTicks;
        scrubbing=scrubbing && !offline;
        // Retail CDmeGameParticleSystem::StartSimulation while scrubbing more
        // than eight systems: shorten the 3 s back-simulation window and
        // lengthen the 15 ms step by 2^(1+log10(n/8)).
        int window=30000,stepTicks=150;
        if(scrubbing && s.particleCount>8){
            const double factor=pow(2.0,1.0+log10(s.particleCount/8.0));
            window=int(30000/factor);
            stepTicks=int(150*factor);
        }
        ParticleHistory history;
        history.step=stepTicks;
        std::vector<std::pair<CDmeDag*,System*>> fresh;
        std::set<DmElementHandle_t> live;
        for(int i=0;i<s.particleCount;++i){
            auto dag=s.particles[i];
            auto id=dag->GetHandle();
            if(!live.insert(id).second)continue;
            auto &p=systems[id];
            auto name=dag->GetValueString("particleSystemType");
            int seed=dag->GetValue<int>("randomSeed");
            int stop=SfmMovieParticleStop(dag);
            int until=MIN(stop,now);
            if(p.token && (until<p.tick || p.type!=name || seed!=p.seed || (p.stop!=INT_MAX && stop!=p.stop)))drop(p);
            // Settled playhead: replace a scrub approximation.
            if(p.token && p.coarse && !scrubbing)drop(p);
            p.stop=stop;
            if(!p.token){
                // Retry on the next output frame or after a definition change.
                // Interactive playback must also pick up edits at a fixed time.
                if(offline && p.failedFrame==frameNumber && p.type==name && p.seed==seed)continue;
                p.failedFrame=-1;
                p.type=name;p.seed=seed;
                const char *file=dag->GetValueString("particleSystemFile");
                if(file && *file){
                    auto catalog=static_cast<IMovieParticleCatalog*>(factory(SFM_PARTICLE_CATALOG,nullptr));
                    if(!catalog || !catalog->Load(file,name))warnParticle(dag,"PCF could not supply the named definition");
                }
                int age=int(std::llround(SfmMovieParticleAge(dag)*10000.));
                p.start=p.tick=now-age;
                if(!offline && until-p.start>window)p.start=p.tick=until-window;
                p.coarse=scrubbing && stepTicks!=150;
                if(scrubbing && window<30000 && until-(now-age)>window)p.coarse=true;
            }
            // A seek or shutter sample may cross the key between frames.
            // Read control points there, not from the destination frame.
            if(p.tick<until && (!p.token || until<now)){
                history.add(dag,p.tick,until);
                fresh.push_back({dag,&p});
            }
        }
        for(auto it=systems.begin();it!=systems.end();){
            if(!live.count(it->first)){drop(it->second);it=systems.erase(it);}
            else ++it;
        }
        if(!fresh.empty()){
            CDisableUndoScopeGuard playback;
            history.prepare(s.shot,now);
            for(auto &pair:fresh)pair.second->start=pair.second->tick=history.starts.at(pair.first);
            LARGE_INTEGER began{},clock{},rate{};
            if(scrubbing){QueryPerformanceFrequency(&rate);QueryPerformanceCounter(&began);}
            for(int t:history.samples){
                if(scrubbing){
                    // Out of budget: the final step below jumps the rest.
                    QueryPerformanceCounter(&clock);
                    if(double(clock.QuadPart-began.QuadPart)/double(rate.QuadPart)>ScrubBudgetSeconds){
                        for(auto &pair:fresh)pair.second->coarse=true;
                        break;
                    }
                }
                history.evaluate(t);
                for(auto &pair:fresh)if(t>=pair.second->start)step(pair.first,*pair.second,t);
            }
            history.evaluate(now,true);
        }
        for(int i=0;i<s.particleCount;++i){
            auto dag=s.particles[i];
            step(dag,systems[dag->GetHandle()],now);
        }
        return true;
    }
    bool apply(CreateInterfaceFn factory,IClientTools *tools,const SfmMovieFrame &s,bool defer=false,bool offline=false,bool scrubbing=false){
        if(!offline)endReplay();
        if(offline && !replay){
            replay=static_cast<ISfmMovieEffects*>(factory(SFM_MOVIE_EFFECTS,nullptr));
            if(replay)last=-1; // A preview event is not in the movie's private list.
        }
        if(replay)replay->Advance(s.globalTicks);
        if(last!=s.frame){
            if(s.eventCount && !connect(factory,tools,s.fps))return false;
            for(int i=0;i<s.eventCount;++i){
                // Recorded temp entities predate authored particle seeds. A
                // frame and event ordinal are stable across separate exports.
                unsigned key=unsigned(s.globalTicks)*2654435761u+unsigned(i)*2246822519u;
                ReplayTemp(tools,s.events[i],int((key & 0x7fffffffU) | 1U));
            }
            last=s.frame;
        }
        // An export starts at the shutter's leading edge. Advancing the
        // center first would force the simulation backwards on every frame.
        return defer || simulate(factory,tools,s,offline,scrubbing);
    }
};
