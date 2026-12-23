struct CachedContext {
    Adapter bound;
    CachedContext *next;
};
struct ContextCache {
    CThreadFastMutex lock;
    CachedContext *head;
    ContextCache():head(NULL) {}
    ~ContextCache() {
        while(head) {
            CachedContext *old=head;
            head=old->next;
            delete old;
        }
    }
    IMatRenderContext *Bind(IMatRenderContext *ctx) {
        if(!ctx) return NULL;
        AUTO_LOCK(lock);
        for(CachedContext *p=head;p;p=p->next)
            if(p->bound.instance==ctx) return reinterpret_cast<IMatRenderContext *>(&p->bound);
        CachedContext *p=new CachedContext;
        p->bound.slots=context;
        p->bound.instance=ctx;
        p->next=head;
        head=p;
        return reinterpret_cast<IMatRenderContext *>(&p->bound);
    }
};
static ContextCache contexts;
static IMatRenderContext *__fastcall GetContext(Adapter *a,void *) {
    typedef IMatRenderContext *(__thiscall *Fn)(void *);
    return contexts.Bind(HostSlot<Fn>(a,103)(a->instance));
}
static IMatRenderContext *__fastcall CreateContext(Adapter *a,void *,MaterialContextType_t type) {
    typedef IMatRenderContext *(__thiscall *Fn)(void *,MaterialContextType_t);
    return contexts.Bind(HostSlot<Fn>(a,108)(a->instance,type));
}
static IMatRenderContext *__fastcall SetContext(Adapter *a,void *,IMatRenderContext *ctx) {
    typedef IMatRenderContext *(__thiscall *Fn)(void *,IMatRenderContext *);
    Adapter *wrapped=reinterpret_cast<Adapter *>(ctx);
    if(wrapped && wrapped->slots==context)
        ctx=static_cast<IMatRenderContext *>(wrapped->instance);
    return contexts.Bind(HostSlot<Fn>(a,109)(a->instance,ctx));
}
