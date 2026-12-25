#include <map>
#include <vector>
// One stable host proxy per TF2 body; never overwrite the provider's vptr.
PASS(67) PASS(68) PASS(69) PASS(70) PASS(71) PASS(72) PASS(73) PASS(74)
PASS(75) PASS(76) PASS(77) PASS(78) PASS(79) PASS(80) PASS(81)
struct ObjectState;
struct Body {
    void **table;
    void *original;
    ObjectState *owner;
    unsigned hints;
    bool alternate;
    bool dead; // destroyed, but the donor has not freed it yet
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
struct VehicleProxy;
struct Link;
struct Extension {
    bool predicted=false;
    int command=0;
    std::map<int,Frame> history;
    std::vector<void *> pending;
    std::map<void *,PlayerProxy *> players;
    std::map<void *,MotionProxy *> motions;
    std::map<void *,VehicleProxy *> vehicles;
    std::map<void *,Link *> springs,constraints,groups;
    bool queued=false;           // the host enabled the donor's delete queue
    std::vector<void *> dead;    // bodies waiting for the donor's next flush
    std::vector<Link *> retired; // constraints waiting for it
    std::map<void *,void *> restored;      // saved identity -> new donor object
    std::map<unsigned,void *> recreated;   // the same for the world, by the low half
    std::vector<void *> attached;          // backs a restored object list
    void forget(void *p) {
        for(auto &item:history) item.second.erase(p);
        for(auto it=restored.begin();it!=restored.end();)
            if(it->second==p) it=restored.erase(it); else ++it;
    }
    ~Extension();
};

struct Friction;
static Friction *snapshot(Body *);
static void releaseSnapshot(Body *,Friction *);
static Body *predictedBody(Body *);
static void synchronize(Body *,void *);
template<bool velocity> static void correct(Body *,const Triple *);
static void checkWheels(Environment *);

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
    // A new body can get the address of one that was just freed.
    void *adopt(void *raw) {
        Body *b=(Body *)wrap(raw);
        if(b) {b->hints=0; b->alternate=b->dead=false;}
        return b;
    }
    bool alive(void *raw) {
        auto it=bodies.find(raw);
        return it!=bodies.end() && !it->second.dead;
    }
    // While the donor only queues the deletion it can still report the body, so
    // the proxy has to last until the flush. See releaseDead.
    void retire(void *raw,bool later) {
        extra.forget(raw);
        if(!later) {bodies.erase(raw); return;}
        Body *b=(Body *)wrap(raw);
        if(!b || b->dead) return;
        b->dead=true;
        extra.dead.push_back(raw);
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
    struct Breaks {
        ObjectState *s; Breaks *host;
        virtual void Broken(void *raw) {
            auto &live=s->extra.constraints;
            auto it=live.find(raw);
            if(it!=live.end()) host->Broken(it->second);
        }
    } breaks;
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
    return e->objects->adopt(D(void *(__thiscall *)(void *,void *,int,void *,void *,void *),N)(e->d,model,mat,pos,ang,params));
}
static void *__fastcall Sphere(Env *e,float r,int mat,void *pos,void *ang,void *params,bool fixed) {
    return e->objects->adopt(D(void *(__thiscall *)(void *,float,int,void *,void *,void *,bool),9)(e->d,r,mat,pos,ang,params,fixed));
}
// Destroyed bodies are queued instead of freed in these two cases.
static bool deferred(Env *e) {return e->objects->extra.queued || invokeSlot<bool>(e->d,35);}
static void __fastcall DestroyBody(Env *e,void *b) {
    void *raw=unwrap(b);
    bool later=deferred(e);
    D(void (__thiscall *)(void *,void *),10)(e->d,raw);
    e->objects->retire(raw,later);
    if(!later) checkWheels(e);
}
static void *__fastcall Fluid(Env *e,void *b,void *p){return D(void *(__thiscall *)(void *,void *,void *),11)(e->d,unwrap(b),p);}
static void *__fastcall Shadow(Env *e,void *b,bool pos,bool rot){return D(void *(__thiscall *)(void *,void *,bool,bool),25)(e->d,unwrap(b),pos,rot);}
static void *__fastcall Player(Env *e,void *b){return D(void *(__thiscall *)(void *,void *),27)(e->d,unwrap(b));}
#define HANDLER(N,T,M) static void __fastcall Bind##N(Env *e,ObjectState::T *p){ \
    ObjectState::T *cb=&e->objects->M;cb->s=e->objects;cb->host=p; D(void (__thiscall *)(void *,void *),N)(e->d,p?cb:NULL); }
HANDLER(33,Solver,solver)
HANDLER(41,Collisions,collisions)
HANDLER(42,Events,events)
HANDLER(43,Breaks,breaks)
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
    return e->objects->adopt(D(void *(__thiscall *)(void *,void *,void *,unsigned,bool),64)(e->d,user,p,n,enable));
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
        if(e->objects->alive(item.first)) item.second.apply(item.first);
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
    if(!e->objects->alive(raw) || !invokeSlot<bool>(e->d,48,raw,target->d)) return false;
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
// Springs, constraints and constraint groups.
struct Link {
    void **table;
    void *raw;
    ObjectState *owner;
    template<int N> static void *object(Link *s) {return s->owner->wrap(invokeSlot<void *>(s->raw,N));}
    static void solve(Link *s,void *a,void *b) {invokeSlot(s->raw,6,unwrap(a),unwrap(b));}
};
// Call right after the donor flushed its delete lists.
static void releaseDead(Env *e) {
    auto &x=ext(e);
    auto &bodies=e->objects->bodies;
    for(void *raw:x.dead) {
        auto it=bodies.find(raw);
        if(it!=bodies.end() && it->second.dead) bodies.erase(it);
    }
    x.dead.clear();
    for(Link *p:x.retired) delete p;
    x.retired.clear();
    checkWheels(e);
}
static void deleteQueue(Env *e,bool on) {ext(e).queued=on;invokeSlot(e->d,50,on);}
static void cleanup(Env *e) {invokeSlot(e->d,49);releaseDead(e);flushShapes(e);}
static void simulate(Env *e,float dt) {
    auto &x=ext(e);
    // The donor flushes at the start of every simulation. Do it here, so that
    // the proxies are gone before a callback creates a body at a freed address.
    invokeSlot(e->d,49);
    releaseDead(e);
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
    if(!x.queued) releaseDead(e); // without the queue it flushes at the end too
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
// The host sets the event handler of a restored controller afterwards.
static MotionProxy *keepMotion(Env *e,void *raw) {
    if(!raw) return nullptr;
    auto p=new MotionProxy{motionSlots,raw,e->objects};
    p->events.self=p;
    p->events.host=nullptr;
    invokeSlot(raw,1,&p->events);
    return ext(e).motions[raw]=p;
}
static void dropMotion(Env *e,MotionProxy *p) {
    if(!p) return;
    ext(e).motions.erase(p->raw);
    invokeSlot(e->d,30,p->raw);
    delete p;
}
static void *springSlots[]={SLOT(0),SLOT(1),SLOT(2),SLOT(3),SLOT(4),
    (void *)&Link::object<5>,(void *)&Link::object<6>};
static void *constraintSlots[]={SLOT(0),SLOT(1),SLOT(2),SLOT(3),SLOT(4),
    (void *)&Link::object<5>,(void *)&Link::object<6>,SLOT(7),SLOT(8),SLOT(9),SLOT(10),SLOT(11),SLOT(12)};
static void *groupSlots[]={SLOT(0),SLOT(1),SLOT(2),SLOT(3),SLOT(4),SLOT(5),(void *)&Link::solve};
static Link *addLink(Env *e,std::map<void *,Link *> &live,void **table,void *raw) {
    if(!raw) return nullptr;
    return live[raw]=new Link{table,raw,e->objects};
}
static void dropLink(Env *e,std::map<void *,Link *> &live,int slot,Link *p) {
    if(!p) return;
    invokeSlot(e->d,slot,p->raw);
    live.erase(p->raw);
    delete p;
}
static Link *makeSpring(Env *e,void *a,void *b,void *params) {
    return addLink(e,ext(e).springs,springSlots,invokeSlot<void *>(e->d,13,unwrap(a),unwrap(b),params));
}
static void dropSpring(Env *e,Link *p) {dropLink(e,ext(e).springs,14,p);}
template<int N> static void *__fastcall Constraint(Env *e,void *a,void *b,void *g,void *params) {
    void *group=g?((Link *)g)->raw:nullptr;
    return addLink(e,ext(e).constraints,constraintSlots,invokeSlot<void *>(e->d,N,unwrap(a),unwrap(b),group,params));
}
static void dropConstraint(Env *e,Link *p) {
    // The donor only queues it while simulating. Nobody may hear of it again,
    // but the proxy has to stay valid as long as the constraint does.
    if(!p || !invokeSlot<bool>(e->d,35)) {dropLink(e,ext(e).constraints,22,p); return;}
    invokeSlot(e->d,22,p->raw);
    ext(e).constraints.erase(p->raw);
    ext(e).retired.push_back(p);
}
static Link *makeGroup(Env *e,void *params) {
    return addLink(e,ext(e).groups,groupSlots,invokeSlot<void *>(e->d,23,params));
}
static void dropGroup(Env *e,Link *p) {
    if(p) ext(e).forget(p->raw);
    dropLink(e,ext(e).groups,24,p);
}
struct VehicleProxy {
    void **table;
    void *raw;
    ObjectState *owner;
    // Raycast vehicles trace with the donor's Ray_t (see SfmRay in physics.cpp).
    // The vehicle argument is the game data of the body, so it needs no proxy.
    struct Trace {
        void *host;
        virtual void ray(const TfRay *in,void *vehicle,void *tr) {
            SfmRay r; toSfm(r,*in);
            invokeSlot(host,0,&r,vehicle,tr);
        }
        virtual void rayWithWater(const TfRay *in,void *vehicle,void *tr) {
            SfmRay r; toSfm(r,*in);
            invokeSlot(host,1,&r,vehicle,tr);
        }
        virtual bool pointInWater(const void *point) {return invokeSlot<bool>(host,2,point);}
    } trace;
    std::vector<void *> wheels;
    static void *wheel(VehicleProxy *s,int i) {return s->owner->wrap(invokeSlot<void *>(s->raw,7,i));}
};
static void *vehicleSlots[]={SLOT(0),SLOT(1),SLOT(2),SLOT(3),SLOT(4),SLOT(5),SLOT(6),
    (void *)&VehicleProxy::wheel,SLOT(8),SLOT(9),SLOT(10),SLOT(11),SLOT(12),SLOT(13),SLOT(14),SLOT(15),SLOT(16)};
static std::vector<void *> wheelsOf(void *raw) {
    std::vector<void *> list;
    int n=invokeSlot<int>(raw,6);
    for(int i=0;i<n;i++) if(void *p=invokeSlot<void *>(raw,7,i)) list.push_back(p);
    return list;
}
// When the body of a vehicle is freed, its controller destroys the wheels.
static void checkWheels(Env *e) {
    for(auto &item:ext(e).vehicles) {
        VehicleProxy *p=item.second;
        if(p->wheels.empty() || !wheelsOf(p->raw).empty()) continue;
        for(void *wheel:p->wheels) e->objects->retire(wheel,false);
        p->wheels.clear();
    }
}
// The controller keeps the trace interface, so the proxy has to exist first.
static VehicleProxy *newVehicle(Env *e,void *trace) {
    auto p=new VehicleProxy{vehicleSlots,nullptr,e->objects};
    p->trace.host=trace;
    return p;
}
static VehicleProxy *keepVehicle(Env *e,VehicleProxy *p,void *raw) {
    if(!raw) {delete p;return nullptr;}
    p->raw=raw;
    p->wheels=wheelsOf(raw);
    return ext(e).vehicles[raw]=p;
}
static VehicleProxy *makeVehicle(Env *e,void *b,void *params,unsigned type,void *trace) {
    auto p=newVehicle(e,trace);
    p=keepVehicle(e,p,invokeSlot<void *>(e->d,31,unwrap(b),params,type,trace?&p->trace:nullptr));
    if(p) for(void *wheel:p->wheels) e->objects->adopt(wheel);
    return p;
}
static void dropVehicle(Env *e,VehicleProxy *p) {
    if(!p) return;
    // It destroys its wheels the same way as DestroyObject does.
    bool later=deferred(e);
    ext(e).vehicles.erase(p->raw);
    invokeSlot(e->d,32,p->raw);
    for(void *wheel:p->wheels) e->objects->retire(wheel,later);
    delete p;
}
Extension::~Extension() {
    for(auto &p:players) delete p.second;
    for(auto &p:motions) delete p.second;
    for(auto &p:vehicles) delete p.second;
    for(auto &p:springs) delete p.second;
    for(auto &p:constraints) delete p.second;
    for(auto &p:groups) delete p.second;
    for(Link *p:retired) delete p;
}

// Donor datamaps only handle 32-bit pointers; convert them and write pointer fields below.
// Bodies and constraint groups save/restore by host proxy address.
struct SfmMap;
struct TfMap;
struct TfField {
    int type; const char *name; int offset[2]; unsigned short count; short flags;
    const char *external; void *ops,*input; TfMap *map; int bytes; void *base; int overrides; float tolerance;
};
struct SfmField {
    int type; const char *name; int offset; unsigned short count; short flags;
    const char *external; void *ops,*input; SfmMap *map; int bytes; void *base; int overrides; float tolerance;
    int flat[2]; unsigned short group;
};
struct TfMap { TfField *fields; int count; const char *name; TfMap *base; };
struct SfmMap { SfmField *fields; int count; const char *name; SfmMap *base; int packed; void *optimized; };
static_assert(sizeof(TfField)==88 && offsetof(TfField,count)==24 && offsetof(TfField,ops)==40 &&
              offsetof(TfField,map)==56 && offsetof(TfField,bytes)==64,"SDK 2013 typedescription_t ABI");
static_assert(sizeof(SfmField)==96 && offsetof(SfmField,count)==20 && offsetof(SfmField,ops)==32 &&
              offsetof(SfmField,map)==48 && offsetof(SfmField,bytes)==56 && offsetof(SfmField,flat)==80,"SFM typedescription_t ABI");
static_assert(sizeof(SfmMap)==48 && offsetof(SfmMap,base)==24,"SFM datamap_t ABI");
// The host calls the field operations with its own stream. Only one save or
// restore runs at a time.
static ObjectState *streaming;
struct FieldInfo { void *field,*owner; SfmField *desc; };
static void writeIdentity(void *save,void *id) {invokeSlot(save,13,(const int *)&id,2);}
static void *readIdentity(void *restore) {
    void *id=nullptr;
    invokeSlot<int>(restore,15,(int *)&id,2,0);
    return id;
}
static void *savedIdentity(void *raw,bool group) {
    if(!group) return streaming->wrap(raw);
    auto &groups=streaming->extra.groups;
    auto it=groups.find(raw);
    return it!=groups.end()?it->second:nullptr;
}
static void *restoredObject(void *id) {
    if(!id) return nullptr;
    auto &x=streaming->extra;
    auto exact=x.restored.find(id);
    if(exact!=x.restored.end()) return exact->second;
    auto low=x.recreated.find((unsigned)(size_t)id);
    return low!=x.recreated.end()?low->second:nullptr;
}
struct PointerOps {
    virtual void Save(const FieldInfo &f,void *save) {
        bool group=!strcmp(f.desc->name,"pGroup");
        for(int i=0;i<f.desc->count;i++) writeIdentity(save,savedIdentity(((void **)f.field)[i],group));
    }
    virtual void Restore(const FieldInfo &f,void *restore) {
        for(int i=0;i<f.desc->count;i++) ((void **)f.field)[i]=restoredObject(readIdentity(restore));
    }
    virtual bool IsEmpty(const FieldInfo &) {return false;}
    virtual void MakeEmpty(const FieldInfo &f) {memset(f.field,0,f.desc->count*sizeof(void *));}
    virtual bool Parse(const FieldInfo &,const char *) {return false;}
};
// CUtlVector<IPhysicsObject *>
struct TfVector { void **memory; int allocated,grow,count; void **elements; };
static_assert(sizeof(TfVector)==32 && offsetof(TfVector,count)==16 && offsetof(TfVector,elements)==24,"CUtlVector ABI");
struct ListOps : PointerOps {
    virtual void Save(const FieldInfo &f,void *save) {
        auto list=(TfVector *)f.field;
        invokeSlot(save,13,(const int *)&list->count,1);
        for(int i=0;i<list->count;i++) writeIdentity(save,savedIdentity(list->memory[i],false));
    }
    virtual void Restore(const FieldInfo &f,void *restore) {
        auto list=(TfVector *)f.field;
        auto &found=streaming->extra.attached;
        int n=0;
        invokeSlot<int>(restore,15,&n,1,0);
        found.clear();
        // The host stores the size of a field in a short.
        for(int i=0;i<n && i<0x7fff/(int)sizeof(void *);i++)
            if(void *p=restoredObject(readIdentity(restore))) found.push_back(p);
        // A negative grow size marks memory which the donor must not free.
        list->memory=list->elements=found.data();
        list->allocated=list->count=(int)found.size();
        list->grow=-1;
    }
    virtual void MakeEmpty(const FieldInfo &) {}
};
static PointerOps pointerOps;
static ListOps listOps;
static SfmMap *hostMap(const TfMap *in) {
    static std::map<const TfMap *,SfmMap *> known;
    if(!in) return nullptr;
    SfmMap *&out=known[in];
    if(out) return out;
    out=new SfmMap{new SfmField[in->count](),in->count,in->name};
    SfmMap *map=out;
    map->base=hostMap(in->base);
    static const char *pointers[]={"pGroup","pObjReference","pObjAttached","pObjStart","pObjEnd","m_pCarBody","m_pWheels"};
    for(int i=0;i<in->count;i++) {
        const TfField &a=in->fields[i];
        SfmField &b=map->fields[i];
        b.type=a.type; b.name=a.name; b.offset=a.offset[0]; b.count=a.count; b.flags=a.flags;
        b.external=a.external; b.ops=a.ops; b.input=a.input; b.map=hostMap(a.map);
        b.bytes=a.bytes; b.tolerance=a.tolerance;
        if(!a.ops) continue;
        // The remaining operations save material names and match SFM's interface.
        for(const char *name:pointers) if(!strcmp(a.name,name)) b.ops=&pointerOps;
        if(!strcmp(a.name,"m_objectList")) b.ops=&listOps;
    }
    return map;
}
// ISave and IRestore as the donor sees them. It uses them for the identity and
// one datamap per object.
struct Stream {
    void **table;
    void *raw;
    void *id;
    static int writeAll(Stream *s,const void *object,const TfMap *map) {
        return invokeSlot<int>(s->raw,5,object,hostMap(map));
    }
    static void writeInt(Stream *s,const int *,int) {writeIdentity(s->raw,s->id);}
    static int readAll(Stream *s,void *object,const TfMap *map) {
        return invokeSlot<int>(s->raw,2,object,hostMap(map));
    }
    static int readInt(Stream *s,int *value,int,int) {
        s->id=readIdentity(s->raw);
        *value=(int)(size_t)s->id;
        return 1;
    }
};
static void *saveSlots[]={SLOT(0),SLOT(1),SLOT(2),SLOT(3),SLOT(4),(void *)&Stream::writeAll,SLOT(6),SLOT(7),
    SLOT(8),SLOT(9),SLOT(10),SLOT(11),SLOT(12),(void *)&Stream::writeInt,SLOT(14),SLOT(15),SLOT(16),SLOT(17),
    SLOT(18),SLOT(19),SLOT(20),SLOT(21),SLOT(22),SLOT(23),SLOT(24),SLOT(25),SLOT(26),SLOT(27),SLOT(28),SLOT(29),
    SLOT(30),SLOT(31),SLOT(32),SLOT(33),SLOT(34),SLOT(35),SLOT(36),SLOT(37),SLOT(38),SLOT(39),SLOT(40),SLOT(41),
    SLOT(42),SLOT(43),SLOT(44),SLOT(45),SLOT(46),SLOT(47),SLOT(48)};
static void *restoreSlots[]={SLOT(0),SLOT(1),(void *)&Stream::readAll,SLOT(3),SLOT(4),SLOT(5),SLOT(6),SLOT(7),
    SLOT(8),SLOT(9),SLOT(10),SLOT(11),SLOT(12),SLOT(13),SLOT(14),(void *)&Stream::readInt,SLOT(16),SLOT(17),
    SLOT(18),SLOT(19),SLOT(20),SLOT(21),SLOT(22),SLOT(23),SLOT(24),SLOT(25),SLOT(26),SLOT(27),SLOT(28),SLOT(29),
    SLOT(30),SLOT(31),SLOT(32),SLOT(33),SLOT(34),SLOT(35),SLOT(36),SLOT(37),SLOT(38),SLOT(39),SLOT(40)};
// PhysInterfaceId_t. Fluid and shadow controllers have no proxies.
enum {SavedObject=1,SavedSpring=3,SavedGroup,SavedConstraint,SavedPlayer=7,SavedMotion,SavedVehicle};
struct SaveParams { void *save,*object; int type; };
struct RestoreParams { void *restore,**object; int type; void *user; const char *name; const void *model; void *env,*trace; };
struct RecreateParams { int count; struct {void *old,*now;} list[1]; };
static bool saveObject(Env *e,const SaveParams *in) {
    if(!in->object) return false;
    Stream stream={saveSlots,in->save,in->object};
    SaveParams p=*in;
    p.save=&stream;
    switch(p.type) {
    case SavedObject: p.object=unwrap(p.object); break;
    case SavedSpring: case SavedGroup: case SavedConstraint: p.object=((Link *)p.object)->raw; break;
    case SavedPlayer: p.object=((PlayerProxy *)p.object)->raw; break;
    case SavedMotion: p.object=((MotionProxy *)p.object)->raw; break;
    case SavedVehicle: p.object=((VehicleProxy *)p.object)->raw; break;
    }
    streaming=e->objects;
    bool ok=invokeSlot<bool>(e->d,51,&p);
    streaming=nullptr;
    return ok;
}
static void preRestore(Env *e,const RecreateParams *in) {
    auto &x=ext(e);
    x.restored.clear();
    x.recreated.clear();
    for(int i=0;i<in->count;i++) {
        void *raw=unwrap(in->list[i].now);
        // Older saves hold only the low half of the world object's address.
        x.recreated[(unsigned)(size_t)in->list[i].old]=raw;
    }
}
static bool restoreObject(Env *e,const RestoreParams *in) {
    Stream stream={restoreSlots,in->restore,nullptr};
    VehicleProxy *vehicle=in->type==SavedVehicle?newVehicle(e,in->trace):nullptr;
    void *raw=nullptr;
    RestoreParams p=*in;
    p.restore=&stream; p.object=&raw; p.env=e->d;
    p.trace=vehicle && in->trace?&vehicle->trace:nullptr;
    streaming=e->objects;
    bool ok=invokeSlot<bool>(e->d,53,&p);
    streaming=nullptr;
    if(!ok) {delete vehicle; return false;}
    if(raw) ext(e).restored[stream.id]=raw;
    switch(in->type) {
    case SavedObject: *in->object=e->objects->adopt(raw); break;
    case SavedSpring: *in->object=addLink(e,ext(e).springs,springSlots,raw); break;
    case SavedGroup: *in->object=addLink(e,ext(e).groups,groupSlots,raw); break;
    case SavedConstraint: *in->object=addLink(e,ext(e).constraints,constraintSlots,raw); break;
    case SavedMotion: *in->object=keepMotion(e,raw); break;
    case SavedVehicle: *in->object=keepVehicle(e,vehicle,raw); break;
    default: *in->object=raw;
    }
    return true;
}
static void postRestore(Env *e) {
    invokeSlot(e->d,54);
    ext(e).restored.clear();
    ext(e).recreated.clear();
}
#undef SLOT

