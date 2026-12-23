#include <map>
#include <vector>
// Compile separately while validating the remaining controller/event surfaces.
// SFM clients receive one stable proxy per TF2 body. Never replace the
// provider's vptr: its own methods must continue seeing the old layout.
PASS(67) PASS(68) PASS(69) PASS(70) PASS(71) PASS(72) PASS(73) PASS(74)
PASS(75) PASS(76) PASS(77) PASS(78) PASS(79) PASS(80) PASS(81)
struct ObjectState;
struct Body {
    void **table;
    void *original;
    ObjectState *owner;
    unsigned hints;
    bool alternate;
    static void __fastcall Resize(Body *,float) { OutputDebugStringA("TF2 body resize unavailable\n"); }
    static void __fastcall Alternate(Body *s,bool b) {s->alternate=b;}
    static void __fastcall Hints(Body *s,unsigned h){s->hints=h;}
    static unsigned __fastcall GetHints(Body *s) {return s->hints;}
    static void *__fastcall Predicted(Body *) {return NULL;}
    static void __fastcall Sync(Body *,void *) {}
    static bool __fastcall Contact(Body *,void *,void **);
};
#include <algorithm>
// Win64 VPhysics031 extensions. All indices below address the donor unless
// the argument is explicitly a host proxy. Keep slot forwarding in slots.asm.
template<class R=void, class... A> static R invokeSlot(void *p,int slot,A... args) {
    return method<R (*)(void *,A...)>(p,slot)(p,args...);
}
struct Triple { float v[3]; };
struct Pose {
    Triple position,angles,linear,angular;
    bool asleep;
    void read(void *p) {
        invokeSlot(p,47,&position,&angles);
        invokeSlot(p,51,&linear,&angular);
        asleep=invokeSlot<bool>(p,2);
    }
    void apply(void *p) const {
        invokeSlot(p,45,&position,&angles,true);
        invokeSlot(p,50,&linear,&angular);
        invokeSlot(p,asleep?25:24);
    }
};
using Frame=std::map<void *,Pose>;
struct PlayerProxy;
struct MotionProxy;
struct Extension {
    bool predicted=false;
    int command=0;
    std::map<int,Frame> history;
    std::vector<void *> pending;
    std::map<void *,PlayerProxy *> players;
    std::map<void *,MotionProxy *> motions;
    void forget(void *p) {
        for(auto &item:history) item.second.erase(p);
    }
    ~Extension();
};

struct Friction;
static Friction *snapshot(Body *);
static void releaseSnapshot(Body *,Friction *);
static Body *predictedBody(Body *);
static void synchronize(Body *,void *);
template<bool velocity> static void correct(Body *,const Triple *);

#define F(i) (void *)&slot##i
static void *bodyTable[]={
    F(0),F(1),F(2),F(3),F(4),F(5),F(6),F(7),F(8),F(9),F(10),F(11),F(12),F(13),F(14),F(15),
    F(16),F(17),F(18),F(19),F(20),F(21),F(22),F(23),F(24),F(25),F(26),F(27),F(28),F(29),F(30),F(31),
    F(32),F(33),F(34),F(35),F(36),F(37),F(38),F(39),F(40),F(41),F(42),(void *)&Body::Resize,
    F(43),F(44),F(45),F(46),F(47),F(48),F(49),F(50),F(51),F(52),F(53),F(54),F(55),
    F(56),F(57),F(58),F(59),F(60),F(61),F(62),F(63),F(64),F(65),(void *)&Body::Contact,
    F(67),F(68),F(69),F(70),F(71),F(72),F(73),F(74),F(75),F(76),F(77),F(78),(void *)&snapshot,(void *)&releaseSnapshot,F(81),
    (void *)&Body::Alternate,(void *)&Body::Hints,(void *)&Body::GetHints,(void *)&predictedBody,(void *)&synchronize,(void *)&correct<false>,(void *)&correct<true>
};
#undef F
static_assert(_countof(bodyTable)==90,"SFM no-welding interface");
static void *unwrap(void *b) {return b && *(void ***)b==bodyTable?((Body *)b)->original:b;}
struct ObjectState {
    Extension extra;
    std::map<void *,Body> bodies;
    std::vector<void *> all;
    void *wrap(void *raw) {
        if(!raw) return NULL;
        Body &b=bodies[raw];
        b.table=bodyTable; b.original=raw; b.owner=this; return &b;
    }
    struct Events {
        ObjectState *s; Events *host;
        virtual void Wake(void *p) {host->Wake(s->wrap(p));}
        virtual void Sleep(void *p) {host->Sleep(s->wrap(p));}
    } events;
    struct Solver {
        ObjectState *s; Solver *host;
        virtual int Collide(void *a,void *b,void *x,void *y) {return host->Collide(s->wrap(a),s->wrap(b),x,y);}
        virtual int Solve(void *a,void *b,void *x,void *y,float dt){return host->Solve(s->wrap(a),s->wrap(b),x,y,dt);}
        virtual bool Freeze(void *a) {return host->Freeze(s->wrap(a));}
        virtual int More(int n) {return host->More(n);}
        virtual bool FreezeContacts(void **p,int n) {
            std::vector<void *> converted;
            for(int i=0;i<n;i++) converted.push_back(s->wrap(p[i]));
            return host->FreezeContacts(n?&converted[0]:NULL,n);
        }
    } solver;
    struct Hit {void *obj[2]; int mat[2]; bool collision,shadow; float delta,speed;void *data;};
    struct Collisions {
        ObjectState *s; Collisions *host;
        Hit convert(Hit *in) {Hit h=*in;h.obj[0]=s->wrap(h.obj[0]);h.obj[1]=s->wrap(h.obj[1]);return h;}
        virtual void Pre(Hit *p){Hit h=convert(p);host->Pre(&h);}
        virtual void Post(Hit *p){Hit h=convert(p);host->Post(&h);}
        virtual void Friction(void *a,float e,int i,int j,void *data){host->Friction(s->wrap(a),e,i,j,data);}
        virtual void Start(void *a,void *b,void *d){host->Start(s->wrap(a),s->wrap(b),d);}
        virtual void End(void *a,void *b,void *d){host->End(s->wrap(a),s->wrap(b),d);}
        virtual void FluidStart(void *a,void *b){host->FluidStart(s->wrap(a),b);}
        virtual void FluidEnd(void *a,void *b){host->FluidEnd(s->wrap(a),b);}
        virtual void Frame(){host->Frame();}
        virtual void Enter(void *a,void *b){host->Enter(s->wrap(a),s->wrap(b));}
        virtual void Leave(void *a,void *b){host->Leave(s->wrap(a),s->wrap(b));}
    } collisions;
};
bool __fastcall Body::Contact(Body *s,void *point,void **other) {
    void *raw=NULL;
    bool ok=method<bool (__thiscall *)(void *,void *,void **)>(s->original,66)(s->original,point,other?&raw:NULL);
    if(ok && other) *other=s->owner->wrap(raw);
    return ok;
}
typedef Environment Env;
#define D(TYPE,SLOT) method<TYPE>(e->d,SLOT)
template<int N> static void *__fastcall Poly(Env *e,void *model,int mat,void *pos,void *ang,void *params) {
    return e->objects->wrap(D(void *(__thiscall *)(void *,void *,int,void *,void *,void *),N)(e->d,model,mat,pos,ang,params));
}
static void *__fastcall Sphere(Env *e,float r,int mat,void *pos,void *ang,void *params,bool fixed) {
    return e->objects->wrap(D(void *(__thiscall *)(void *,float,int,void *,void *,void *,bool),9)(e->d,r,mat,pos,ang,params,fixed));
}
static void __fastcall DestroyBody(Env *e,void *b) {
    void *raw=unwrap(b);
    D(void (__thiscall *)(void *,void *),10)(e->d,raw);
    e->objects->extra.forget(raw); e->objects->bodies.erase(raw);
}
static void *__fastcall Fluid(Env *e,void *b,void *p){return D(void *(__thiscall *)(void *,void *,void *),11)(e->d,unwrap(b),p);}
static void *__fastcall Spring(Env *e,void *a,void *b,void *p){return D(void *(__thiscall *)(void *,void *,void *,void *),13)(e->d,unwrap(a),unwrap(b),p);}
template<int N> static void *__fastcall Constraint(Env *e,void *a,void *b,void *g,void *p){
    return D(void *(__thiscall *)(void *,void *,void *,void *,void *),N)(e->d,unwrap(a),unwrap(b),g,p);
}
static void *__fastcall Shadow(Env *e,void *b,bool pos,bool rot){return D(void *(__thiscall *)(void *,void *,bool,bool),25)(e->d,unwrap(b),pos,rot);}
static void *__fastcall Player(Env *e,void *b){return D(void *(__thiscall *)(void *,void *),27)(e->d,unwrap(b));}
static void *__fastcall Vehicle(Env *e,void *b,void *p,unsigned n,void *g){return D(void *(__thiscall *)(void *,void *,void *,unsigned,void *),31)(e->d,unwrap(b),p,n,g);}
#define HANDLER(N,T,M) static void __fastcall Bind##N(Env *e,ObjectState::T *p){ \
    ObjectState::T *cb=&e->objects->M;cb->s=e->objects;cb->host=p; D(void (__thiscall *)(void *,void *),N)(e->d,p?cb:NULL); }
HANDLER(33,Solver,solver)
HANDLER(41,Collisions,collisions)
HANDLER(42,Events,events)
#undef HANDLER
static void __fastcall Active(Env *e,void **list){
    int count=D(int (__thiscall *)(void *),45)(e->d); D(void (__thiscall *)(void *,void **),46)(e->d,list);
    for(int i=0;i<count;i++)list[i]=e->objects->wrap(list[i]);
}
static void **__fastcall All(Env *e,int *n){
    int count=0;void **raw=D(void **(__thiscall *)(void *,int *),47)(e->d,&count);
    if(n)*n=count;
    std::vector<void *> &all=e->objects->all;
    all.resize(count);
    for(int i=0;i<count;i++) all[i]=e->objects->wrap(raw[i]);
    return count?&all[0]:NULL;
}
// SFM and SDK 2013 Ray_t differ at +64 (see SfmRay in physics.cpp).
static void __fastcall TraceRayEnv(Env *e,const SfmRay *ray,unsigned mask,void *filter,void *tr){
    TfRay r; toTf(r,*ray);
    D(void (__thiscall *)(void *,const TfRay *,unsigned,void *,void *),56)(e->d,&r,mask,filter,tr);
}
static unsigned __fastcall Size(Env *e,void *b){return D(unsigned (__thiscall *)(void *,void *),62)(e->d,unwrap(b));}
static void __fastcall Serialize(Env *e,void *b,void *p,unsigned n){D(void (__thiscall *)(void *,void *,void *,unsigned),63)(e->d,unwrap(b),p,n);}
static void *__fastcall Unserialize(Env *e,void *user,void *p,unsigned n,bool enable){
    return e->objects->wrap(D(void *(__thiscall *)(void *,void *,void *,unsigned,bool),64)(e->d,user,p,n,enable));
}
#undef D

typedef void *(__fastcall *PolyFn)(Env *,void *,int,void *,void *,void *);
typedef void *(__fastcall *ConstraintFn)(Env *,void *,void *,void *,void *);

static Extension &ext(Env *e) { return e->objects->extra; }
static void setPrediction(Env *e,bool on) {
    if(ext(e).predicted!=on) ext(e).history.clear();
    ext(e).predicted=on;
}
static bool isPrediction(Env *e) {return ext(e).predicted;}
static void command(Env *e,int n) {ext(e).command=n;}
static int current(Env *e) {return ext(e).command;}
static void discard(Env *e,int n) {
    auto &h=ext(e).history;
    h.erase(h.begin(),h.lower_bound(n));
}
static void restore(Env *e) {
    auto &x=ext(e);
    auto found=x.history.find(x.command);
    if(!x.predicted || found==x.history.end()) return;
    // Position writes can fire game callbacks which retire other objects.
    Frame copy=found->second;
    for(auto &item:copy)
        if(e->objects->bodies.count(item.first)) item.second.apply(item.first);
}
static Body *predictedBody(Body *b) {
    return b->owner->extra.predicted && !invokeSlot<bool>(b->original,1) ? b : nullptr;
}
template<bool velocity> static void correct(Body *b,const Triple *delta) {
    auto &x=b->owner->extra;
    for(auto &frame:x.history) {
        auto it=frame.second.find(b->original);
        if(it==frame.second.end()) continue;
        Triple &t=velocity?it->second.linear:it->second.position;
        for(int i=0;i<3;i++) t.v[i]+=delta->v[i];
    }
}
static void synchronize(Body *b,void *other) {
    if(!other || other==b) return;
    Pose state;
    state.read(unwrap(other));
    state.apply(b->original);
    if(*(void ***)other==bodyTable) {
        b->alternate=((Body *)other)->alternate;
        b->hints=((Body *)other)->hints;
    }
}
static bool transfer(Env *e,void *object,Env *target) {
    if(!target || !object || target==e) return false;
    auto raw=unwrap(object);
    auto &src=e->objects->bodies;
    if(!src.count(raw) || !invokeSlot<bool>(e->d,48,raw,target->d)) return false;
    ext(e).forget(raw);
    auto node=src.extract(raw);
    node.mapped().owner=target->objects;
    auto &dst=target->objects->bodies;
    dst.erase(raw);
    dst.insert(std::move(node)); // preserve addresses held by game entities
    return true;
}
static void queueCollide(Env *e,void *shape) {
    auto &pending=ext(e).pending;
    if(shape && std::find(pending.begin(),pending.end(),shape)==pending.end())
        pending.push_back(shape);
}
static void flushShapes(Env *e,bool shutdown=false) {
    auto &pending=ext(e).pending;
    if(pending.empty()) return;
    auto collision=donor("VPhysicsCollision007",nullptr);
    for(auto it=pending.begin();it!=pending.end();) {
        if(!shutdown && invokeSlot<bool>(e->d,55,*it)) {++it;continue;}
        invokeSlot(collision,16,*it);
        it=pending.erase(it);
    }
}
static void cleanup(Env *e) {invokeSlot(e->d,49);flushShapes(e);}
static void simulate(Env *e,float dt) {
    auto &x=ext(e);
    // Apply the difference as a velocity impulse. Leave gravity toggles,
    // sleeping bodies and the normal environment gravity under IVP control.
    Triple gravity;
    invokeSlot(e->d,4,&gravity);
    for(auto &pair:e->objects->bodies) {
        Body &b=pair.second;
        if(!b.alternate || invokeSlot<bool>(pair.first,2) ||
           !invokeSlot<bool>(pair.first,7) || !invokeSlot<bool>(pair.first,10)) continue;
        Triple dv;
        for(int i=0;i<3;i++) dv.v[i]=(e->alternate[i]-gravity.v[i])*dt;
        invokeSlot(pair.first,52,&dv,(void *)nullptr);
    }
    invokeSlot(e->d,34,dt);
    if(!x.predicted) return;
    auto &frame=x.history[x.command];
    frame.clear();
    int count=0;
    auto list=All(e,&count);
    for(int i=0;i<count;i++) {
        void *p=unwrap(list[i]);
        if(!invokeSlot<bool>(p,1)) frame[p].read(p);
    }
    // Bound clients which stop acknowledging commands.
    while(x.history.size()>256) x.history.erase(x.history.begin());
}


// Preserve host identities through controller calls and donor callbacks.
struct Friction {
    void **table;
    void *raw;
    ObjectState *owner;
    static void *object(Friction *s,int i) {
        return s->owner->wrap(invokeSlot<void *>(s->raw,2,i));
    }
};
#define SLOT(n) (void *)&slot##n
static void *frictionSlots[]={SLOT(0),SLOT(1),(void *)&Friction::object,SLOT(3),SLOT(4),
    SLOT(5),SLOT(6),SLOT(7),SLOT(8),SLOT(9),SLOT(10),SLOT(11),SLOT(12),SLOT(13)};
static Friction *snapshot(Body *b) {
    auto raw=invokeSlot<void *>(b->original,79);
    return raw ? new Friction{frictionSlots,raw,b->owner} : nullptr;
}
static void releaseSnapshot(Body *b,Friction *f) {
    if(!f) return;
    invokeSlot(b->original,80,f->raw);
    delete f;
}
struct PlayerProxy {
    void **table;
    void *raw;
    ObjectState *owner;
    struct Events {
        ObjectState *owner;
        void *host;
        virtual int shouldMove(void *p,void *pos) {
            return invokeSlot<int>(host,0,owner->wrap(p),pos);
        }
    } events;
    static void update(PlayerProxy *s,void *pos,void *vel,float t,bool grounded,void *ground) {
        invokeSlot(s->raw,1,pos,vel,t,grounded,unwrap(ground));
    }
    static void handler(PlayerProxy *s,void *host) {
        s->events.owner=s->owner;
        s->events.host=host;
        invokeSlot(s->raw,2,host?&s->events:nullptr);
    }
    static void set(PlayerProxy *s,void *b) {invokeSlot(s->raw,5,unwrap(b));}
    static void *get(PlayerProxy *s) {return s->owner->wrap(invokeSlot<void *>(s->raw,10));}
    static unsigned contact(PlayerProxy *s,unsigned short mask) {
        unsigned flags=invokeSlot<bool>(s->raw,3)?1:0;
        auto body=invokeSlot<void *>(s->raw,10);
        if(!mask || !body) return flags;
        auto snap=invokeSlot<void *>(body,79);
        if(!snap) return flags;
        while(invokeSlot<bool>(snap,1)) {
            auto other=invokeSlot<void *>(snap,2,1);
            if(other && (invokeSlot<unsigned short>(other,19)&mask)) {flags|=2; break;}
            invokeSlot(snap,12);
        }
        invokeSlot(body,80,snap);
        return flags;
    }
};
static void *playerSlots[]={SLOT(0),(void *)&PlayerProxy::update,(void *)&PlayerProxy::handler,
    SLOT(3),SLOT(4),(void *)&PlayerProxy::set,SLOT(6),SLOT(7),SLOT(8),SLOT(9),
    (void *)&PlayerProxy::get,SLOT(11),SLOT(12),SLOT(13),SLOT(14),SLOT(15),SLOT(16),
    (void *)&PlayerProxy::contact};
static PlayerProxy *makePlayer(Env *e,void *b) {
    auto raw=invokeSlot<void *>(e->d,27,unwrap(b));
    if(!raw) return nullptr;
    return ext(e).players[raw]=new PlayerProxy{playerSlots,raw,e->objects};
}
static void dropPlayer(Env *e,PlayerProxy *p) {
    if(!p) return;
    ext(e).players.erase(p->raw);
    invokeSlot(e->d,28,p->raw);
    delete p;
}
struct MotionProxy {
    void **table;
    void *raw;
    ObjectState *owner;
    struct Events {
        MotionProxy *self;
        void *host;
        virtual int simulate(void *,void *obj,float dt,void *linear,void *angular) {
            return host?invokeSlot<int>(host,0,self,self->owner->wrap(obj),dt,linear,angular):0;
        }
    } events;
    static void handler(MotionProxy *s,void *h) {s->events.host=h;}
    static void attach(MotionProxy *s,void *b,bool check) {invokeSlot(s->raw,2,unwrap(b),check);}
    static void detach(MotionProxy *s,void *b) {invokeSlot(s->raw,3,unwrap(b));}
    static void objects(MotionProxy *s,void **out) {
        int n=invokeSlot<int>(s->raw,4);
        invokeSlot(s->raw,5,out);
        for(int i=0;i<n;i++) out[i]=s->owner->wrap(out[i]);
    }
};
static void *motionSlots[]={SLOT(0),(void *)&MotionProxy::handler,(void *)&MotionProxy::attach,
    (void *)&MotionProxy::detach,SLOT(4),(void *)&MotionProxy::objects,SLOT(6),SLOT(7),SLOT(8)};
static MotionProxy *makeMotion(Env *e,void *host) {
    auto p=new MotionProxy{motionSlots,nullptr,e->objects};
    p->events.self=p;
    p->events.host=host;
    p->raw=invokeSlot<void *>(e->d,29,&p->events);
    if(!p->raw) {delete p;return nullptr;}
    return ext(e).motions[p->raw]=p;
}
static void dropMotion(Env *e,MotionProxy *p) {
    if(!p) return;
    ext(e).motions.erase(p->raw);
    invokeSlot(e->d,30,p->raw);
    delete p;
}
Extension::~Extension() {
    for(auto &p:players) delete p.second;
    for(auto &p:motions) delete p.second;
}
#undef SLOT

