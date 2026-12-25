#include "movie_particles.h"
#include "mathlib/simdrandom.h"
#include "tier1/utlbuffer.h"
#include "dmxloader/dmxelement.h"
#include "dmxloader/dmxloader.h"
thread_local CParticleSystemDefinition *sfmMovieDefinition=nullptr;
thread_local int sfmMovieSeed=0;
thread_local bool sfmCreatingMovieParticle=false;

class CMovieParticleCapture final:public IMovieParticleCapture {
public:
    void Snapshot(void *ctx,void (*visit)(void*,const MovieParticleSnapshot &)) override {
        if(!visit || !ParticleMgr())return;
        static_assert(MAX_PARTICLE_CONTROL_POINTS<=64,"Capture needs a larger control point mask");
        matrix3x4_t points[MAX_PARTICLE_CONTROL_POINTS];
        int entities[MAX_PARTICLE_CONTROL_POINTS];
        for(auto *fx=ParticleMgr()->FirstNewEffect();fx;fx=ParticleMgr()->NextNewEffect(fx)){
            // Playback collections live in the same list but are stepped by
            // the movie clock. Never capture them a second time.
            if(!fx->ShouldSimulate() || fx->GetRemoveFlag() || !fx->IsValid())continue;
            const char *name=fx->GetName();
            if(!name || !*name || !fx->m_pCPInfo || fx->m_nNumControlPointsAllocated<=0)continue;
            int count=MIN(MAX_PARTICLE_CONTROL_POINTS,fx->m_nNumControlPointsAllocated);
            count=MIN(count,MAX(1,fx->GetHighestControlPoint()+1));
            unsigned long long numeric=0;
            for(int i=0;i<count;++i){
                const auto &cp=fx->ControlPoint(i);
                // MatrixVectors in Step returns right = -column 1.
                points[i].Init(cp.m_ForwardVector,-cp.m_RightVector,cp.m_UpVector,cp.m_Position);
                if(fx->IsNonPositionalControlPoint(i))numeric|=1ULL<<i;
                // A cleared CP can still contain its old owner handle.
                C_BaseEntity *object=cp.m_pObject?fx->GetControlPointEntity(i).Get():nullptr;
                entities[i]=object?object->entindex():-1;
            }
            auto *owner=fx->GetOwner();
            int id=fx->GetToolParticleEffectId();
            if(id==TOOLPARTICLESYSTEMID_INVALID)id=fx->AllocateToolParticleEffectId();
            MovieParticleSnapshot snapshot={id,fx->MovieRandomSeed(),owner?owner->entindex():-1,count,
                name,fx->IsEmitting(),numeric,points,entities};
            visit(ctx,snapshot);
        }
    }
};
static CMovieParticleCapture s_MovieParticleCapture;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CMovieParticleCapture,IMovieParticleCapture,SFM_PARTICLE_CAPTURE,s_MovieParticleCapture);
#include "filesystem.h"
// Defined in particles.lib. Preserve live definitions during on-demand imports.
extern bool ImportMovieParticleFile(const char *file);
// A Portal 2 effect recorded in Portal 2 mode and replayed under a game whose manifest does not
// list Portal 2's files: import them on the first miss. They come from the mounted Portal 2
// content (tf2_assets.cpp) and never replace a definition the active game already has.
static void ImportPortalParticles(const char *name){
    static const char *const files[]={"particles/portals.pcf","particles/portalgun.pcf",
        "particles/portal_projectile.pcf"};
    static bool imported=false;   // definitions stay in the dictionary once read
    if(imported || !g_pParticleSystemMgr || !g_pFullFileSystem || g_pParticleSystemMgr->FindParticleSystem(name))return;
    for(const char *file:files)
        if(g_pFullFileSystem->FileExists(file,"GAME"))imported=ImportMovieParticleFile(file) || imported;
    if(auto *def=g_pParticleSystemMgr->FindParticleSystem(name))def->PrecacheForMovie();
}
// The client owns particle definitions, scene registration and weak references.
// Movie time advances once per sample, independently of host redraws.
struct MovieParticleState {
    HPARTICLEFFECT effect;
    SIMDRandStreamContext random;
    Vector last[MAX_PARTICLE_CONTROL_POINTS];
    int count=0;
    bool boundsValid=false;
};
class CMovieParticles final : public IMovieParticles, public IMovieParticleBounds {
public:
    void *Create(const char *name,int seed) override {
        // The legacy session predates the wall / midair split in explosion.pcf.
        if(!Q_stricmp(name,"ExplosionCore") && !g_pParticleSystemMgr->FindParticleSystem(name))
            name="ExplosionCore_MidAir";
        ImportPortalParticles(name);
        auto previousSeed=sfmMovieSeed;
        bool creating=sfmCreatingMovieParticle;
        // Zero requests a wall-clock seed from CParticleCollection. Old
        // recordings without an explicit seed must still replay identically.
        sfmMovieSeed=seed?seed:1;
        auto *ref=new MovieParticleState;
        ref->random.Seed(sfmMovieSeed);
        CScopedSIMDRandStream random(ref->random);
        sfmCreatingMovieParticle=true;
        auto *fx=CNewParticleEffect::Create(nullptr,name);
        sfmCreatingMovieParticle=creating;
        sfmMovieSeed=previousSeed;
        if(!fx || !fx->IsValid()){
            if(fx)Discard(fx);
            delete ref;
            return nullptr;
        }
        fx->SetShouldSimulate(false);
        fx->SetFirstFrameFlag(false);
        ref->effect=fx;
        return ref;
    }
    void Step(void *token,const matrix3x4_t &world,const matrix3x4_t *points,int count,float dt,bool emitting) override {
        auto *state=static_cast<MovieParticleState*>(token);
        CNewParticleEffect *fx=state->effect;
        if(!fx || !fx->IsValid()) return;
        // Random forces and position locks use the SIMD generator even
        // when the collection itself has an authored seed.
        CScopedSIMDRandStream random(state->random);
        Vector target[MAX_PARTICLE_CONTROL_POINTS];
        count=MIN(count,MAX_PARTICLE_CONTROL_POINTS);
        for(int i=0;i<count;++i){
            matrix3x4_t m=points[i];
            if(!fx->IsNonPositionalControlPoint(i)) ConcatTransforms(world,points[i],m);
            Vector pos,f,r,u;
            MatrixGetColumn(m,3,pos);
            MatrixVectors(m,&f,&r,&u);
            target[i]=pos;
            if(i>=state->count)state->last[i]=pos;
            fx->SetControlPointOrientation(i,f,r,u);
        }
        if(!emitting)fx->StopEmission();
        // The editor simulates at 66 Hz between movie samples.
        // Move the emitter on each substep so fast trails stay continuous.
        float t=0;
        for(;t+0.015f<dt;t+=0.015f){
            float u=(t+0.015f)/dt;
            for(int i=0;i<count;++i)
                fx->SetControlPoint(i,state->last[i]+(target[i]-state->last[i])*u);
            fx->Simulate(0.015f);
        }
        for(int i=0;i<count;++i){
            fx->SetControlPoint(i,target[i]);
            state->last[i]=target[i];
        }
        state->count=count;
        fx->Simulate(dt-t);
        state->boundsValid=fx->RecalculateBoundingBox();
        fx->DetectChanges();
    }
    bool GetWorldBounds(void *token,float *mins,float *maxs) override {
        if(!token || !mins || !maxs)return false;
        auto *state=static_cast<MovieParticleState*>(token);
        CNewParticleEffect *fx=state->effect;
        if(!state->boundsValid || !fx || !fx->IsValid() || fx->GetRemoveFlag())return false;
        Vector low,high;
        fx->GetBounds(&low,&high);
        if(!low.IsValid() || !high.IsValid() || low.x>high.x || low.y>high.y || low.z>high.z)return false;
        low.CopyToArray(mins);
        high.CopyToArray(maxs);
        return true;
    }
    void Release(void *token) override {
        auto *ref=static_cast<MovieParticleState*>(token);
        CNewParticleEffect *fx=ref->effect;
        if(fx)Discard(fx);
        delete ref;
    }
private:
    // Stopping alone is not enough: only a simulated effect is found finished
    // and removed, and nothing is simulated while game particles are hidden.
    // Every backward seek would then leave its effects in the leaf system.
    static void Discard(CNewParticleEffect *fx){
        fx->StopEmission(false,true);
        fx->SetRemoveFlag();
    }
};
static CMovieParticles s_MovieParticles;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CMovieParticles,IMovieParticles,SFM_MOVIE_PARTICLES,s_MovieParticles);
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CMovieParticles,IMovieParticleBounds,SFM_PARTICLE_BOUNDS,s_MovieParticles);

#include "filesystem.h"

// Resolve the exact GAME file the particle picker enumerates, without adding
// its names to the particle manager or changing existing film instances.
extern "C" __declspec(dllexport) int SFMPetReadFile(const char *path,void *ctx,
    void (*copy)(void*,const void*,int)){
    if(!g_pFullFileSystem || !path || !copy || Q_strlen(path)>=MAX_PATH ||
       Q_strnicmp(path,"particles/",10))return 0;
    // Only normalized GAME paths. Reject drive names, path-ID overrides,
    // empty and dot segments, and Win32 trailing-dot/space aliases.
    const char *segment=path+10;
    for(const char *p=segment;;++p){
        if(!*p || *p=='/'){
            if(p==segment || p[-1]=='.' || p[-1]==' ')return 0;
            if(!*p){
                if(p-segment<=4 || Q_stricmp(p-4,".pcf"))return 0;
                break;
            }
            segment=p+1;
        }else if(static_cast<unsigned char>(*p)<32 || strchr("\\:*?\"<>|",*p))return 0;
    }
    auto file=g_pFullFileSystem->Open(path,"rb","GAME");
    if(!file)return 0;
    const unsigned int size=g_pFullFileSystem->Size(file);
    if(!size || size>128u*1024*1024){
        g_pFullFileSystem->Close(file);
        return 0;
    }
    CUtlBuffer bytes(0,int(size));
    const int received=g_pFullFileSystem->Read(bytes.Base(),int(size),file);
    g_pFullFileSystem->Close(file);
    if(received!=int(size))return 0;
    copy(ctx,bytes.Base(),received);
    return 1;
}

// Defined in particles.lib. Preserve live definitions during on-demand imports.
extern bool ImportMovieParticleFile(const char *file);
class CMovieParticleCatalog final:public IMovieParticleCatalog {
public:
    void List(const char *file,void *ctx,void (*append)(void*,const char*)) override {
        if(!g_pParticleSystemMgr || !append)return;
        if(file && *file){
            CUtlVector<CUtlString> names;
            g_pParticleSystemMgr->GetParticleSystemsInFile(file,&names);
            for(int i=0;i<names.Count();++i)append(ctx,names[i].String());
            return;
        }
        int count=g_pParticleSystemMgr->GetParticleSystemCount();
        for(int i=0;i<count;++i){
            auto name=g_pParticleSystemMgr->GetParticleSystemNameFromIndex(ParticleSystemHandle_t(i));
            if(name && *name && Q_stricmp(name,"Unknown"))append(ctx,name);
        }
    }
    bool Load(const char *file,const char *name) override {
        if(!g_pParticleSystemMgr || !name || !*name)return false;
        auto def=g_pParticleSystemMgr->FindParticleSystem(name);
        if(!def){
            if(!file || Q_strlen(file)>=MAX_PATH)return false;
            char path[MAX_PATH];
            Q_strncpy(path,file,sizeof(path));
            Q_FixSlashes(path,'/');
            if(Q_strnicmp(path,"particles/",10) || Q_strstr(path,"..") || Q_strstr(path,":") ||
               !Q_GetFileExtension(path) || Q_stricmp(Q_GetFileExtension(path),"pcf"))return false;
            if(!ImportMovieParticleFile(path))return false;
            def=g_pParticleSystemMgr->FindParticleSystem(name);
            if(!def)return false;
        }
        // Imported definitions have no map precache entry. Level switches can
        // also uncache a definition that is still present in the dictionary.
        def->PrecacheForMovie();
        return true;
    }
    bool Controls(const char *name,unsigned long long &used,unsigned long long &numeric) override {
        used=numeric=0;
        if(!g_pParticleSystemMgr)return false;
        ImportPortalParticles(name);   // asked at session open, before playback creates the effect
        auto probe=g_pParticleSystemMgr->CreateParticleCollection(name,0.f,1);
        if(!probe)return false;
        for(int i=0;i<MAX_PARTICLE_CONTROL_POINTS && i<64;++i){
            if(probe->ReadsControlPoint(i))used|=1ULL<<i;
            if(probe->IsNonPositionalControlPoint(i))numeric|=1ULL<<i;
        }
        delete probe;
        return true;
    }
};
static CMovieParticleCatalog s_MovieCatalog;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CMovieParticleCatalog,IMovieParticleCatalog,SFM_PARTICLE_CATALOG,s_MovieCatalog);

class CMovieInstances final:public IMovieParticleInstances {
public:
    bool Snapshot(const char *name,void *ctx,void (*copy)(void*,const void*,int)) override {
        if(!g_pParticleSystemMgr || !name || !*name || !copy || !g_pParticleSystemMgr->FindParticleSystem(name))return false;
        CUtlBuffer data;
        if(!g_pParticleSystemMgr->WriteParticleConfigFile(name,data,true) || !data.TellPut())return false;
        copy(ctx,data.Base(),data.TellPut());
        return true;
    }
    void *CreateInstance(const void *id,const void *bytes,int size,int seed) override {
        if(!g_pParticleSystemMgr || !id || !bytes || size<1)return nullptr;
        DmObjectId_t key;
        V_memcpy(&key,id,sizeof(key));
        auto *def=g_pParticleSystemMgr->FindParticleSystem(key);
        if(!def){
            CUtlBuffer data(bytes,size,CUtlBuffer::READ_ONLY);
            // A private graph has no map precache entry. Load its materials
            // and those of child effects before registering the collection.
            if(!g_pParticleSystemMgr->ReadParticleConfigFile(data,true))return nullptr;
            def=g_pParticleSystemMgr->FindParticleSystem(key);
            if(!def)return nullptr;
        }
        // CNewParticleEffect normally resolves a name. Supply the private
        // definition only for the duration of this movie constructor.
        // Level shutdown uncaches all materials, including private definitions
        // whose IDs survive the transition. Precache is idempotent.
        def->PrecacheForMovie();
        auto *previous=sfmMovieDefinition;
        sfmMovieDefinition=def;
        void *token=s_MovieParticles.Create(def->GetName(),seed);
        sfmMovieDefinition=previous;
        return token;
    }
};
static CMovieInstances s_MovieInstances;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CMovieInstances,IMovieParticleInstances,SFM_PARTICLE_INSTANCES,s_MovieInstances);

// PET requests a single sample in effect-local coordinates. Particle vectors
// use four-wide SoA storage, even for the constant (zero stride) attributes.
static int CopyPetSample(CParticleCollection *fx,float *points,int capacity){
    int count=0;
    for(int i=0;i<fx->m_nActiveParticles && count<capacity;++i){
        const float *pos=fx->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,i);
        const float *rgb=fx->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,i);
        float *dst=points+count*8;
        dst[0]=pos[0]; dst[1]=pos[4]; dst[2]=pos[8];
        dst[3]=fabsf(*fx->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,i));
        dst[4]=rgb[0]; dst[5]=rgb[4]; dst[6]=rgb[8];
        dst[7]=*fx->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,i)
              * *fx->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA2,i);
        bool finite=true;
        for(int j=0;j<8;++j)finite&=IsFinite(dst[j]);
        if(!finite)continue;
        for(int j=4;j<8;++j)dst[j]=clamp(dst[j],0.f,1.f);
        ++count;
    }
    for(auto *child=fx->m_Children.m_pHead;child && count<capacity;child=child->m_pNext)
        count+=CopyPetSample(child,points+count*8,capacity-count);
    return count;
}

// Called on the client thread with an isolated graph (private IDs throughout).
// Reuse the manager's definition until the edit changes its ID. Never attach
// this temporary collection to the scene or advance an existing movie effect.
struct PetEffect {
    CParticleCollection *fx=nullptr;
    ~PetEffect(){delete fx;}
    int create(const void *id,const void *bytes,int size,int seed){
        if(!g_pParticleSystemMgr || !id || !bytes || size<1)return -1;
        DmObjectId_t key;
        V_memcpy(&key,id,sizeof(key));
        auto *def=g_pParticleSystemMgr->FindParticleSystem(key);
        if(!def){
            CUtlBuffer data(bytes,size,CUtlBuffer::READ_ONLY);
            if(!g_pParticleSystemMgr->ReadParticleConfigFile(data,true))return -2;
            def=g_pParticleSystemMgr->FindParticleSystem(key);
            if(!def)return -3;
        }
        def->PrecacheForMovie();
        fx=g_pParticleSystemMgr->CreateParticleCollection(key,0.f,seed?seed:1);
        return fx && fx->IsValid()?0:-4;
    }
    int simulate(float seconds,const float *xyz,int cpCount,int flags){
        if(!IsFinite(seconds) || seconds<0.f || seconds>60.f || cpCount<0 ||
           cpCount>MAX_PARTICLE_CONTROL_POINTS || (cpCount && !xyz))return -1;
        // Both vector controls and numeric parameters are in PET-local coordinates.
        // Leave controls managed internally by the effect untouched.
        Vector cp[MAX_PARTICLE_CONTROL_POINTS];cp[0]=vec3_origin;
        int used[MAX_PARTICLE_CONTROL_POINTS],count=0;
        for(int i=0;i<MAX(1,cpCount);++i){
            if(i && !fx->ReadsControlPoint(i))continue;
            if(cpCount)cp[i].Init(xyz[i*3],xyz[i*3+1],xyz[i*3+2]);
            if(!cp[i].IsValid())return -1;
            used[count++]=i;
            fx->SetControlPointOrientation(i,Vector(1,0,0),Vector(0,-1,0),Vector(0,0,1));
            fx->SetControlPointParent(i,i);
        }
        int stopMs=(flags>>8)-1;
        float stopTime=stopMs*.001f;
        float t=0.f;
        // Split at the requested stop, including when it falls between two ticks.
        do{
            for(int j=0;j<count;++j)fx->SetControlPoint(used[j],cp[used[j]]);
            if(stopMs>=0 && t>=stopTime){
                fx->StopEmission(false,false,false,true);
                stopMs=-1;
            }
            float next=MIN(seconds,t+.015f);
            if(stopMs>=0)next=MIN(next,stopTime);
            fx->Simulate(next-t);
            t=next;
        }while(t<seconds);
        if(stopMs>=0 && t>=stopTime)fx->StopEmission(false,false,false,true);
        return 0;
    }
};
extern "C" __declspec(dllexport) int SFMPetControls(const void *id,const void *bytes,int size,
    unsigned long long *used,unsigned long long *numeric){
    if(!used || !numeric)return -1;
    *used=*numeric=0;
    PetEffect effect;
    int result=effect.create(id,bytes,size,1);
    if(result)return result;
    for(int i=0;i<MAX_PARTICLE_CONTROL_POINTS;++i){
        if(effect.fx->ReadsControlPoint(i))*used|=1ULL<<i;
        if(effect.fx->IsNonPositionalControlPoint(i))*numeric|=1ULL<<i;
    }
    return 0;
}
extern "C" __declspec(dllexport) int SFMPetSamples(const void *id,const void *bytes,int size,
    int seed,float seconds,float *points,int capacity,const float *xyz,int cpCount,int flags){
    if(!points || capacity<1)return -1;
    PetEffect effect;
    int result=effect.create(id,bytes,size,seed);
    if(result)return result;
    result=effect.simulate(seconds,xyz,cpCount,flags);
    return result?result:CopyPetSample(effect.fx,points,capacity);
}
extern "C" __declspec(dllexport) int SFMPetPreview(const void *id,const void *bytes,int size,
    int seed,float seconds,float *points,int capacity){
    return SFMPetSamples(id,bytes,size,seed,seconds,points,capacity,nullptr,0,0);
}

#include "pet_render.inl"

// Optional companion to the 001 factory interface. Keep its vtable stable
// for existing movie hosts, and copy names during the synchronous callbacks.
extern "C" __declspec(dllexport) bool SFMPetFunctionCatalog(int type,void *ctx,
    void (*category)(void*,int,const char*),void (*entry)(void*,const char*,int,unsigned int)){
    if(!g_pParticleSystemMgr || !category || !entry || type<FUNCTION_RENDERER ||
       type>=PARTICLE_FUNCTION_COUNT || type==FUNCTION_CHILDREN)return false;
    const auto &list=g_pParticleSystemMgr->GetAvailableParticleOperatorList(ParticleFunctionType_t(type));
    for(int i=0;i<FILTER_COUNT;++i)
        category(ctx,i,g_pParticleSystemMgr->GetFilterName(ParticleFilterType_t(i)));
    for(int i=0;i<list.Count();++i){
        auto def=list[i];
        if(!def || def->IsObsolete() || !def->GetName())continue;
        entry(ctx,def->GetName(),int(def->GetId()),def->GetFilter());
    }
    return true;
}
class CMovieParticleFactories final:public IMovieParticleFactories {
    bool valid(int type)const{return type>=FUNCTION_RENDERER && type<PARTICLE_FUNCTION_COUNT && type!=FUNCTION_CHILDREN;}
public:
    void List(int type,void *ctx,void (*append)(void*,const char*)) override {
        if(!g_pParticleSystemMgr || !append || !valid(type))return;
        const auto &entries=g_pParticleSystemMgr->GetAvailableParticleOperatorList(ParticleFunctionType_t(type));
        for(int i=0;i<entries.Count();++i)
            if(entries[i] && !entries[i]->IsObsolete() && entries[i]->GetName())append(ctx,entries[i]->GetName());
    }
    bool Default(int type,const char *name,void *ctx,void (*copy)(void*,const void*,int)) override {
        if(!g_pParticleSystemMgr || !name || !copy || !valid(type))return false;
        const auto &entries=g_pParticleSystemMgr->GetAvailableParticleOperatorList(ParticleFunctionType_t(type));
        for(int i=0;i<entries.Count();++i){
            auto factory=entries[i];
            if(!factory || factory->IsObsolete() || !factory->GetName() || Q_stricmp(name,factory->GetName()))continue;
            DECLARE_DMX_CONTEXT();
            CDmxElement *element=CreateDmxElement("DmeParticleOperator");
            if(!element)return false;
            element->SetValue("name",factory->GetName());
            element->SetValue("functionName",factory->GetName());
            auto instance=factory->CreateInstance(element->GetId());
            if(!instance){CleanupDMX(element);return false;}
            auto unpack=factory->GetUnpackStructure();
            if(unpack){element->UnpackIntoStructure(instance,unpack);element->AddAttributesFromStructure(instance,unpack);}
            delete instance;
            CUtlBuffer data;
            bool ok=SerializeDMX(data,element) && data.TellPut()>0;
            if(ok)copy(ctx,data.Base(),data.TellPut());
            CleanupDMX(element);
            return ok;
        }
        return false;
    }
};
static CMovieParticleFactories s_MovieFactories;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CMovieParticleFactories,IMovieParticleFactories,SFM_PARTICLE_FACTORIES,s_MovieFactories);
