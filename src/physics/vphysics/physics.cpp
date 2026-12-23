#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

typedef void *(__cdecl *Factory)(const char *,int *);
static Factory donor;
extern "C" __declspec(dllexport) void * __cdecl CreateInterface(const char *,int *);
extern "C" IMAGE_DOS_HEADER __ImageBase;
static bool resolve() {
    if (donor) return true;
    wchar_t path[MAX_PATH];
    DWORD n=GetModuleFileNameW((HMODULE)&__ImageBase,path,MAX_PATH);
    if (!n || n>=MAX_PATH) return false;
    wchar_t *file=wcsrchr(path,L'\\');
    if (!file || wcscpy_s(file+1, MAX_PATH-(file+1-path), L"vphysics_tf.dll")) return false;
    HMODULE h=LoadLibraryW(path);
    if (!h) return false;
    donor=(Factory)GetProcAddress(h,"CreateInterface");
    return donor!=NULL;
}
template<class F> static F method(void *p,int slot) { return (F)(*(void ***)p)[slot]; }
// SFM's (Portal 2 era) cmodel.h inserts m_pWorldAxisTransform at +64, so its
// m_IsRay/m_IsSwept sit at +72/+73. SDK 2013, which vphysics_tf.dll was built
// against, keeps them at +64/+65. Convert every Ray_t handed to the donor, or
// it reads the low bytes of the pointer (normally NULL) as m_IsRay.
// The engine applies m_pWorldAxisTransform itself (ClipRayToBBox only).
struct alignas(16) SfmRay { float start[4],delta[4],offset[4],extents[4]; const void *axis; bool isRay,isSwept; };
struct alignas(16) TfRay { float start[4],delta[4],offset[4],extents[4]; bool isRay,isSwept; };
static_assert(sizeof(SfmRay)==80 && offsetof(SfmRay,axis)==64 && offsetof(SfmRay,isRay)==72 && offsetof(SfmRay,isSwept)==73,"SFM Ray_t ABI");
static_assert(sizeof(TfRay)==80 && offsetof(TfRay,isRay)==64 && offsetof(TfRay,isSwept)==65,"SDK 2013 Ray_t ABI");
static void toTf(TfRay &out,const SfmRay &in) {
    memcpy(&out,&in,offsetof(TfRay,isRay));
    out.isRay=in.isRay; out.isSwept=in.isSwept;
}
// trace_t (CGameTrace) has the same layout in both trees: SFM's extra
// worldSurfaceIndex fills SDK padding. This view only reads hit flags.
struct TraceView {
    float startpos[3],endpos[3],normal[3],dist; unsigned char type,signbits,pad[2];
    float fraction; int contents; unsigned short dispFlags; bool allsolid,startsolid;
    float fractionleftsolid; const char *name; short props; unsigned short flags;
    int hitgroup; short physicsbone; unsigned short worldSurfaceIndex; void *ent; int hitbox;
};
static_assert(sizeof(TraceView)==104 && offsetof(TraceView,fraction)==44 && offsetof(TraceView,allsolid)==54 &&
              offsetof(TraceView,startsolid)==55 && offsetof(TraceView,ent)==88,"trace_t ABI");
// convertconvexparams_t: SFM has six flags (float at +8, hull at +16); SDK 2013 three (+4, +8).
struct SfmConvertParams { bool outer,drag,optimized,checkOptimal,fastInertia,aabbTree; float epsilon; void *hull; };
struct TfConvertParams { bool outer,drag,optimized; float epsilon; void *hull; };
static_assert(sizeof(SfmConvertParams)==24 && offsetof(SfmConvertParams,epsilon)==8 && offsetof(SfmConvertParams,hull)==16,"SFM convertconvexparams_t ABI");
static_assert(sizeof(TfConvertParams)==16 && offsetof(TfConvertParams,epsilon)==4 && offsetof(TfConvertParams,hull)==8,"SDK 2013 convertconvexparams_t ABI");
struct Donor {
    virtual bool Connect(Factory)=0;
    virtual void Disconnect()=0;
    virtual void *QueryInterface(const char *)=0;
    virtual int Init()=0;
    virtual void Shutdown()=0;
    virtual void *CreateEnvironment()=0;
    virtual void DestroyEnvironment(void *)=0;
    virtual void *GetActiveEnvironmentByIndex(int)=0;
    virtual void *CreateObjectPairHash()=0;
    virtual void DestroyObjectPairHash(void *)=0;
    virtual void *FindOrCreateCollisionSet(unsigned,int)=0;
    virtual void *FindCollisionSet(unsigned)=0;
    virtual void DestroyAllCollisionSets()=0;
};
#define PASS(i) extern "C" void slot##i();
PASS(0) PASS(1) PASS(2) PASS(3) PASS(4) PASS(5) PASS(6) PASS(7) PASS(8) PASS(9) PASS(10) PASS(11) PASS(12) PASS(13) PASS(14) PASS(15) PASS(16) PASS(17) PASS(18) PASS(19) PASS(20) PASS(21) PASS(22) PASS(23) PASS(24) PASS(25) PASS(26) PASS(27) PASS(28) PASS(29) PASS(30) PASS(31) PASS(32) PASS(33) PASS(34) PASS(35) PASS(37) PASS(40) PASS(41) PASS(42) PASS(43) PASS(46) PASS(47) PASS(48) PASS(49) PASS(50) PASS(51)
 PASS(36) PASS(38) PASS(39) PASS(44) PASS(45) PASS(52) PASS(53) PASS(54) PASS(55) PASS(56) PASS(57) PASS(58) PASS(59) PASS(60) PASS(61) PASS(62) PASS(63) PASS(64) PASS(65) PASS(66)
// TF2 stops at 66. SFM adds 67..70. Keep the provider's original object
// unchanged because TF2 code may call through its own vtable internally.
struct Environment {
    void **vtable;
    void *d;
    float alternate[3];
    Environment *next;
#ifdef SFM_OBJECT_BRIDGE
    struct ObjectState *objects;
#endif
    static void __fastcall SetAlternateGravity(Environment *self,const float *gravity) {
        memcpy(self->alternate,gravity,sizeof(self->alternate));
    }
    static void __fastcall GetAlternateGravity(Environment *self,float *gravity) {
        memcpy(gravity,self->alternate,sizeof(self->alternate));
    }
    static float __fastcall GetDeltaFrameTime(Environment *self,int ticks) {
        typedef float (__thiscall *Read)(void *);
        float step=method<Read>(self->d,36)(self->d);
        float now=method<Read>(self->d,38)(self->d);
        float nextTime=method<Read>(self->d,40)(self->d);
        return nextTime-now+ticks*step;
    }
    static void __fastcall ForceObjectsToSleep(Environment *,void **list,int n) {
        for(int i=0;i<n;i++) if(list[i])
            method<void (__thiscall *)(void *)>(list[i],25)(list[i]);
    }
};
#ifdef SFM_OBJECT_BRIDGE
#include "object_bridge.inc"
#endif
#ifdef SFM_OBJECT_BRIDGE
#define BRIDGE(N,F) (void *)(F)
#else
#define BRIDGE(N,F) (void *)&slot##N
#endif
static void *environmentTable[]={
    (void *)&slot0,
    (void *)&slot1,
    (void *)&slot2,
    (void *)&slot3,
    (void *)&slot4,
    (void *)&slot5,
    (void *)&slot6,
    BRIDGE(7,(PolyFn)&Poly<7>),
    BRIDGE(8,(PolyFn)&Poly<8>),
    BRIDGE(9,Sphere),
    BRIDGE(10,DestroyBody),
    BRIDGE(11,Fluid),
    (void *)&slot12,
    BRIDGE(13,Spring),
    (void *)&slot14,
    BRIDGE(15,(ConstraintFn)&Constraint<15>),
    BRIDGE(16,(ConstraintFn)&Constraint<16>),
    BRIDGE(17,(ConstraintFn)&Constraint<17>),
    BRIDGE(18,(ConstraintFn)&Constraint<18>),
    BRIDGE(19,(ConstraintFn)&Constraint<19>),
    BRIDGE(20,(ConstraintFn)&Constraint<20>),
    BRIDGE(21,(ConstraintFn)&Constraint<21>),
    (void *)&slot22,
    (void *)&slot23,
    (void *)&slot24,
    BRIDGE(25,Shadow),
    (void *)&slot26,
    BRIDGE(27,makePlayer),
    BRIDGE(28,dropPlayer),
    BRIDGE(29,makeMotion),
    BRIDGE(30,dropMotion),
    BRIDGE(31,Vehicle),
    (void *)&slot32,
    BRIDGE(33,Bind33),
    BRIDGE(34,simulate),
    (void *)&slot35,
    (void *)&slot36,
    (void *)&slot37,
    (void *)&slot38,
    (void *)&slot39,
    (void *)&slot40,
    BRIDGE(41,Bind41),
    BRIDGE(42,Bind42),
    (void *)&slot43,
    (void *)&slot44,
    (void *)&slot45,
    BRIDGE(46,Active),
    BRIDGE(47,All),
    BRIDGE(48,transfer),
    BRIDGE(49,cleanup),
    (void *)&slot50,
    (void *)&slot51,
    (void *)&slot52,
    (void *)&slot53,
    (void *)&slot54,
    (void *)&slot55,
    BRIDGE(56,TraceRayEnv),
    (void *)&slot57,
    (void *)&slot58,
    (void *)&slot59,
    (void *)&slot60,
    (void *)&slot61,
    BRIDGE(62,Size),
    BRIDGE(63,Serialize),
    BRIDGE(64,Unserialize),
    (void *)&slot65,
    (void *)&slot66,

    (void *)&Environment::SetAlternateGravity,(void *)&Environment::GetAlternateGravity,
    (void *)&Environment::GetDeltaFrameTime,(void *)&Environment::ForceObjectsToSleep, (void *)&setPrediction, (void *)&isPrediction, (void *)&command, (void *)&current, (void *)&discard, (void *)&restore, (void *)&queueCollide
};
#undef BRIDGE
static Environment *active;
static Environment *wrap(void *d) {
    if(!d) return NULL;
    for(Environment *e=active;e;e=e->next) if(e->d==d) return e;
    Environment *env=new Environment();
#ifdef SFM_OBJECT_BRIDGE
    env->objects=new ObjectState();
#endif
    env->vtable=environmentTable; env->d=d; env->next=active;
    active=env;
    return env;
}
struct App {
    Donor *d;
    virtual bool Connect(Factory f) { return f && d->Connect(f); }
    virtual void Disconnect() { d->Disconnect(); }
    virtual void *QueryInterface(const char *s) { return CreateInterface(s,NULL); }
    virtual int Init() { return d->Init(); }
    virtual void Shutdown() { d->Shutdown(); }
    virtual const void *GetDependencies() { return NULL; }
    virtual int GetTier() { return 1; }
    virtual void Reconnect(Factory,const char *) {} // No shared ICvar layout.
    virtual void *CreateEnvironment() { return wrap(d->CreateEnvironment()); }
    virtual void DestroyEnvironment(void *e) { 
        Environment **link=&active;
        while(*link && *link!=e) link=&(*link)->next;
        if(!*link) return;
        Environment *env=*link;
        d->DestroyEnvironment(env->d);
        *link=env->next;
#ifdef SFM_OBJECT_BRIDGE
        flushShapes(env,true); delete env->objects;
#endif
        delete env;
     }
    virtual void *GetActiveEnvironmentByIndex(int i) {return wrap(d->GetActiveEnvironmentByIndex(i));}
    virtual void *CreateObjectPairHash() {return d->CreateObjectPairHash();}
    virtual void DestroyObjectPairHash(void *p) {d->DestroyObjectPairHash(p);}
    virtual void *FindOrCreateCollisionSet(unsigned id,int n) {return d->FindOrCreateCollisionSet(id,n);}
    virtual void *FindCollisionSet(unsigned id) {return d->FindCollisionSet(id);}
    virtual void DestroyAllCollisionSets() {d->DestroyAllCollisionSets();}
};
struct Handler {
    virtual void Key(void *,const char *,const char *)=0;
    virtual void Defaults(void *)=0;
};
struct Solid {
    char name[512],parent[512],surface[512];
    float center[3];
};
struct Params {
    float *center;
    float mass,inertia,damping,rotDamping,limit;
    char *name;
    void *user;
    float volume,drag;
    int enabled;
};
struct SfmSolid { Solid body; int index,contents; Params params; };
struct TfSolid { int index; Solid body; Params params; };
static_assert(sizeof(SfmSolid)==0x658 && sizeof(TfSolid)==0x650,"Win64 solid ABI");
template<class A,class B> static void translate(A &a,B &b) {
    a.body=b.body; a.index=b.index; a.params=b.params;
    if (b.params.center==b.body.center) a.params.center=a.body.center;
    if (b.params.name==b.body.name) a.params.name=a.body.name;
}
struct SolidHandler : Handler {
    SfmSolid *s; Handler *h;
    virtual void Defaults(void *out) {
        if (h) h->Defaults(s); else memset(s,0,sizeof(*s));
        translate(*(TfSolid *)out,*s);
    }
    virtual void Key(void *out,const char *k,const char *v) {
        translate(*s,*(TfSolid *)out);
        if (h) h->Key(s,k,v);
        translate(*(TfSolid *)out,*s);
    }
};
struct ExtraHandler : Handler {
    bool friction; Handler *h;
    virtual void Defaults(void *out) {
        if (!friction) return;
        if (h) h->Defaults(out); else memset(out,0,20);
    }
    virtual void Key(void *out,const char *k,const char *v) {
        if (friction) {
            const char *names[]={"animfrictionmin","animfrictionmax","animfrictiontimein","animfrictiontimeout","animfrictiontimehold"};
            for (int i=0;i<5;i++) if (!_stricmp(k,names[i])) { ((float *)out)[i]=(float)atof(v);return; }
        } else {
            struct Rules { int self; void *set; };
            Rules *r=(Rules *)out;
            if (!_stricmp(k,"selfcollisions")) { if(r) r->self=0; return; }
            if (!_stricmp(k,"collisionpair")) {
                const char *comma=strchr(v,',');
                if (comma && r && r->self && r->set)
                    method<void (__thiscall *)(void *,int,int)>(r->set,0)(r->set,atoi(v),atoi(comma+1));
                return;
            }
        }
        if(h) h->Key(out,k,v);
    }
};
struct Parser {
    void *coll,*raw;
    Parser() : coll(NULL),raw(NULL) {}
    Parser(void *c,const char *text) : coll(c),raw(method<void *(__thiscall *)(void *,const char *)>(c,38)(c,text)) {}
    virtual ~Parser() { if(raw) method<void (__thiscall *)(void *,void *)>(coll,39)(coll,raw); }
    virtual const char *Name() { return method<const char *(__thiscall *)(void *)>(raw,1)(raw); }
    virtual bool Finished() { return method<bool (__thiscall *)(void *)>(raw,2)(raw); }
    void parse(int i,void *o,Handler *h) { method<void (__thiscall *)(void *,void *,Handler *)>(raw,i)(raw,o,h); }
    virtual void ParseSolid(SfmSolid *s,Handler *h) {
        TfSolid t={}; SolidHandler cb; cb.s=s; cb.h=h;
        parse(3,&t,&cb); translate(*s,t);
    }
    virtual void ParseFluid(void *o,Handler *h) {parse(4,o,h);}
    virtual void ParseRagdoll(void *o,Handler *h) {parse(5,o,h);}
    virtual void ParseSurfaceTable(void *o,Handler *h) {parse(6,o,h);}
    virtual void ParseCustom(void *o,Handler *h) {parse(7,o,h);}
    virtual void ParseVehicle(void *o,Handler *h) {parse(8,o,h);}
    virtual void SkipBlock() {method<void (__thiscall *)(void *)>(raw,9)(raw);}
    virtual void ParseRules(void *o,Handler *h) {ExtraHandler cb; cb.friction=false; cb.h=h; parse(7,o,&cb);}
    virtual void ParseFriction(void *o,Handler *h) {ExtraHandler cb; cb.friction=true; cb.h=h; parse(7,o,&cb);}
};
#include "packed.inc"
struct VCollide { unsigned short count,size; void **solids; const char *text; void *user; };
struct Collision {
    void *d;
    void *slots[58]; // SFM IPhysicsCollision: 0..56 plus TraceBoxAA (57)
    void bind(void *provider) {
        d=provider;
        void **custom=*(void ***)this;
        slots[0]=(void *)&slot0;
        slots[1]=(void *)&slot1;
        slots[2]=(void *)&slot2;
        slots[3]=(void *)&slot3;
        slots[4]=(void *)&slot4;
        slots[5]=(void *)&slot5;
        slots[6]=(void *)&slot6;
        slots[7]=(void *)&slot7;
        slots[8]=(void *)&slot8;
        slots[9]=(void *)&slot9;
        slots[10]=(void *)&slot10;
        slots[11]=(void *)&slot11;
        slots[12]=(void *)&slot12;
        slots[13]=(void *)&slot13;
        slots[14]=(void *)&slot14;
        slots[15]=(void *)&slot15;
        slots[16]=(void *)&slot16;
        slots[17]=(void *)&slot17;
        slots[18]=(void *)&slot18;
        slots[19]=(void *)&slot19;
        slots[20]=(void *)&slot20;
        slots[21]=(void *)&slot21;
        slots[22]=(void *)&slot22;
        slots[23]=(void *)&slot23;
        slots[24]=(void *)&slot24;
        slots[25]=(void *)&slot25;
        slots[26]=(void *)&slot26;
        slots[27]=(void *)&slot27;
        slots[28]=(void *)&slot28;
        slots[29]=(void *)&slot29;
        slots[30]=(void *)&slot30;
        slots[31]=(void *)&slot31;
        slots[32]=(void *)&slot32;
        slots[33]=(void *)&slot33;
        slots[34]=(void *)&slot34;
        slots[35]=(void *)&slot35;
        slots[41]=(void *)&slot40;
        slots[42]=(void *)&slot41;
        slots[43]=(void *)&slot42;
        slots[44]=(void *)&slot43;
        slots[47]=(void *)&slot46;
        slots[48]=(void *)&slot47;
        slots[49]=(void *)&slot48;
        slots[50]=(void *)&slot49;
        slots[51]=(void *)&slot50;
        slots[52]=(void *)&slot51;

        // In virtual declaration order below (no overloaded names: MSVC
        // regroups overloads). 15/31/32 overwrite plain forwarders above.
        const int special[]={36,37,38,39,40,45,46,53,54,55,56,31,32,57,15};
        for(int i=0;i<_countof(special);i++) slots[special[i]]=custom[i];
        *(void ***)this=slots;
    }
    virtual void Load(VCollide *out,int count,const char *data,int length,bool swap) {
        out->user=NULL;
        method<void (__thiscall *)(void *,VCollide *,int,const char *,int,bool)>(d,36)(d,out,count,data,length,swap);
    }

    virtual void Unload(VCollide *p) {
        if(!p) return;
        Collision::FreeUserData(p);
        method<void (__thiscall *)(void *,VCollide *)>(d,37)(d,p);
        memset(p,0,sizeof(*p));
    }
    virtual Parser *FromCollision(VCollide *p) {
        if(p && (p->count&0x8000)) return new PackedParser(p->text,p->size);
        return Collision::FromText(p?p->text:NULL);
    }
    virtual Parser *FromText(const char *text) {return new Parser(d,text?text:"");}
    virtual void Destroy(Parser *p) {delete p;}

    virtual Collision *ThreadContextCreate() {
        Collision *ctx=new Collision;
        ctx->d=method<void *(__thiscall *)(void *)>(d,44)(d);
        if (!ctx->d) { delete ctx; return NULL; }
        if(ctx->d==d) {delete ctx;return this;}
        ctx->bind(ctx->d); return ctx;
    }
    virtual void ThreadContextDestroy(Collision *ctx) {
        if(!ctx || ctx==this) return;
        method<void (__thiscall *)(void *,void *)>(d,45)(d,ctx->d); delete ctx;
    }

    virtual float Radius(void *solid) {
        if(!solid) return 0;
        float r=method<float (__thiscall *)(void *)>(solid,10)(solid);
        if(r>0) return r;
        // TF2 inherits a zero-returning GetSphereRadius for compact solids.
        // Recover the immutable IVP upper_limit_radius (metres) through the
        // public serialization API, without reading TF2 private pointers.
        int bytes=method<int (__thiscall *)(void *,void *)>(d,17)(d,solid);
        if(bytes<76) return 0;
        char *buf=(char *)malloc(bytes);
        if(!buf) return 0;
        int size=method<int (__thiscall *)(void *,char *,void *,bool)>(d,18)(d,buf,solid,false);
        if(size==bytes && !memcmp(buf,"VPHY",4) && !buf[6] && !buf[7] && !memcmp(buf+72,"IVPS",4)) {
            memcpy(&r,buf+28+24,4);
            r*=1.0f/0.0254f;
        }
        free(buf);
        return r;
    }
    static void *allocator() {
        void **ptr=(void **)GetProcAddress(GetModuleHandleA("tier0.dll"),"g_pMemAlloc");
        return ptr?*ptr:NULL;
    }
    virtual void *AllocateUserData(VCollide *p,size_t n) {
        if(!p) return NULL;
        Collision::FreeUserData(p);
        void *a=allocator();
        if(a && n) p->user=method<void *(__thiscall *)(void *,size_t)>(a,1)(a,n);
        return p->user;
    }
    virtual void FreeUserData(VCollide *p) {
        if(!p || !p->user) return;
        void *a=allocator();
        if(a) method<void (__thiscall *)(void *,void *)>(a,5)(a,p->user);
        p->user=NULL;
    }
    virtual void Check(VCollide *,const char *) {} // Stock trace-speed diagnostic only.
    // Members below are reached through slots[], so calls between them must
    // stay qualified (Collision::X) rather than virtual.
    // SFM 31: TraceBox(const Ray_t&,unsigned mask,IConvexInfo*,const CPhysCollide*,const Vector&,const QAngle&,trace_t*)
    virtual void TraceRayMasked(const SfmRay &ray,unsigned mask,void *convex,const void *collide,const float *origin,const float *angles,TraceView *tr) {
        TfRay r; toTf(r,ray);
        method<void (__thiscall *)(void *,const TfRay &,unsigned,void *,const void *,const float *,const float *,TraceView *)>(d,31)(d,r,mask,convex,collide,origin,angles,tr);
    }
    // SFM 32: TraceBox(const Ray_t&,const CPhysCollide*,const Vector&,const QAngle&,trace_t*)
    virtual void TraceRayCollide(const SfmRay &ray,const void *collide,const float *origin,const float *angles,TraceView *tr) {
        TfRay r; toTf(r,ray);
        method<void (__thiscall *)(void *,const TfRay &,const void *,const float *,const float *,TraceView *)>(d,32)(d,r,collide,origin,angles,tr);
    }
    // SFM 57: bool TraceBoxAA(const Ray_t&,const CPhysCollide*,trace_t*). Portal 2
    // traces the player against portal-local collision with it. The SDK 2013 donor
    // has no such slot: sweep at the origin with no rotation. Always fill the trace
    // (several callers ignore the result) and report CGameTrace::DidHit(): a true
    // return makes UTIL_Portal_TraceRay stamp the portal surface onto the trace.
    virtual bool TraceBoxAA(const SfmRay &ray,const void *collide,TraceView *tr) {
        static const float zero[3]={0,0,0};
        if(!tr) return false;
        if(!collide) {
            memset(tr,0,sizeof(*tr));
            tr->fraction=1.0f;
            for(int i=0;i<3;i++) { tr->startpos[i]=ray.start[i]+ray.offset[i]; tr->endpos[i]=tr->startpos[i]+ray.delta[i]; }
            return false;
        }
        Collision::TraceRayCollide(ray,collide,zero,zero,tr);
        return tr->startsolid || tr->allsolid || tr->fraction<1.0f;
    }
    // SFM 15: ConvertConvexToCollideParams(CPhysConvex**,int,const convertconvexparams_t&).
    // The SFM-only flags (optimal tracing, fast inertia, AABB tree) have no SDK 2013 field.
    virtual void *ConvertParams(void **convex,int count,const SfmConvertParams &p) {
        TfConvertParams t; t.outer=p.outer; t.drag=p.drag; t.optimized=p.optimized; t.epsilon=p.epsilon; t.hull=p.hull;
        return method<void *(__thiscall *)(void *,void **,int,const TfConvertParams &)>(d,15)(d,convex,count,t);
    }
};
static_assert(sizeof(Collision)==sizeof(void *)*60,"Collision: vptr, donor, 58 slots");
#include <mutex>
// SDK 2013 surface data has two footstep sound names and 16-bit sound handles.
// The SFM contract separates walk/run sounds and caches 32-bit sound hashes.
struct GameProps { float speed,jump; unsigned short material; unsigned char climb,pad; };
struct TfSurface { float params[11]; unsigned short sounds[10]; GameProps game; short handles[10]; };
struct SfmSurface { float params[11]; unsigned short sounds[12]; GameProps game; unsigned hashes[12]; };
static_assert(sizeof(TfSurface)==96 && sizeof(SfmSurface)==128,"surface ABI");
struct Surfaces {
    void *d;
    std::mutex cacheLock;
    std::map<int,SfmSurface> cache;
    virtual ~Surfaces() {}
    virtual int Parse(const char *name,const char *data) {
        std::lock_guard<std::mutex> lock(cacheLock);
        int count=method<int (*)(void *,const char *,const char *)>(d,1)(d,name,data);
        for(auto &item:cache) update(item.first,&item.second);
        return count;
    }
    virtual int Count() {return method<int (*)(void *)>(d,2)(d);}
    virtual int Index(const char *name) {return method<int (*)(void *,const char *)>(d,3)(d,name);}
    virtual void Properties(int index,float *density,float *thickness,float *friction,float *elasticity) {
        method<void (*)(void *,int,float *,float *,float *,float *)>(d,4)(d,index,density,thickness,friction,elasticity);
    }
    SfmSurface *update(int index,SfmSurface *out) {
        auto raw=method<const TfSurface *(*)(void *,int)>(d,5)(d,index);
        if(!raw) return NULL;
        if(!out) out=&cache[index];
        memcpy(out->params,raw->params,sizeof(out->params));
        memcpy(out->sounds,raw->sounds,2*sizeof(unsigned short));
        memcpy(out->sounds+2,raw->sounds,sizeof(raw->sounds));
        out->game=raw->game;
        memset(out->hashes,0xff,sizeof(out->hashes));
        return out;
    }
    virtual SfmSurface *Data(int index) {
        std::lock_guard<std::mutex> lock(cacheLock);
        auto it=cache.find(index);
        return it==cache.end()?update(index,NULL):&it->second;
    }
    virtual const char *String(unsigned short id) {return method<const char *(*)(void *,unsigned short)>(d,6)(d,id);}
    virtual const char *Name(int index) {return method<const char *(*)(void *,int)>(d,7)(d,index);}
    virtual void Remap(int *table,int size) {method<void (*)(void *,int *,int)>(d,8)(d,table,size);}
    virtual void Params(int index,void *p) {method<void (*)(void *,int,void *)>(d,9)(d,index,p);}
    // Match CDefSaveRestoreOps defaults. TF2 offers no material persistence
    // service and the Portal game proxy assumes this pointer is non-null.
    struct Defaults {
        virtual void Save(const void *,void *) {}
        virtual void Restore(const void *,void *) {}
        virtual bool IsEmpty(const void *) {return false;}
        virtual void MakeEmpty(const void *) {}
        virtual bool Parse(const void *,const char *) {return false;}
    } defaults;
    virtual void *GetMaterialIndexDataOps() {return &defaults;}
};
static Surfaces surfaces;


static App app;
static Collision collision;
extern "C" __declspec(dllexport) void * __cdecl CreateInterface(const char *name,int *status) {
    if (!name || !resolve()) {if(status)*status=1;return NULL;}
    void *p=donor(name,status);
    if (!p) return NULL;
    if (!strcmp(name,"VPhysics031")) {app.d=(Donor *)p;return &app;}
    if (!strcmp(name,"VPhysicsCollision007")) {if (!collision.d) collision.bind(p);return &collision;}
    if (!strcmp(name,"VPhysicsSurfaceProps001")) {surfaces.d=p;return &surfaces;}
    return p;
}

