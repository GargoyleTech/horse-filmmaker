// Included inside SfmTF. Use the SDK type within the client and the SFM wire type only at interfaces.
struct HostView {
    int x,y,width,height;
    unsigned char fields[0xf4-16];
};
static_assert(sizeof(HostView)==0xf4, "SFM CViewSetup mismatch");
static_assert(sizeof(CViewSetup)==0x104, "Portal CViewSetup mismatch");
static_assert(offsetof(CViewSetup,m_bOrtho)==0x20, "invalid view payload offset");
static_assert(offsetof(CViewSetup,m_flOffCenterRight)==0xfc, "invalid view flag offset");

static void ToClient(CViewSetup &v,const HostView &in) {
    v.x=v.m_nUnscaledX=in.x; v.y=v.m_nUnscaledY=in.y;
    v.width=v.m_nUnscaledWidth=in.width; v.height=v.m_nUnscaledHeight=in.height;
    memcpy(&v.m_bOrtho,in.fields,sizeof(in.fields));
}
static void ToHost(HostView &out,const CViewSetup &v) {
    out.x=v.x; out.y=v.y; out.width=v.width; out.height=v.height;
    // Portal's last three padding bytes cannot be treated as a valid SFM bitfield.
    memcpy(out.fields,&v.m_bOrtho,sizeof(out.fields)-3);
    memset(out.fields+sizeof(out.fields)-3,0,3);
}
static void __fastcall ClientRender(Adapter *a,void *,const HostView &in,int flags,int draw) {
    CViewSetup view;
    ToClient(view,in);
    static_cast<IBaseClientDLL *>(a->instance)->RenderView(view,flags,draw);
}
static bool __fastcall PlayerView(Adapter *a,void *,HostView &out) {
    CViewSetup view;
    if(!static_cast<IBaseClientDLL *>(a->instance)->GetPlayerView(view)) return false;
    ToHost(out,view);
    return true;
}
template<typename F> static F HostSlot(Adapter *a,unsigned i) {
    return reinterpret_cast<F>((*static_cast<Entry **>(a->instance))[i]);
}
static void __fastcall PushDepth(Adapter *a,void *,IMatRenderContext *,const CViewSetup &v,int flags,ITexture *tex,VPlane *planes,ITexture *depth) {
    HostView h; ToHost(h,v);
    typedef void (__thiscall *Fn)(void *,const HostView &,int,ITexture *,VPlane *,ITexture *);
    HostSlot<Fn>(a,39)(a->instance,h,flags,tex,planes,depth);
}
template<int slot> static void __fastcall PushView(Adapter *a,void *,IMatRenderContext *,const CViewSetup &v,int flags,ITexture *tex,VPlane *planes) {
    HostView h; ToHost(h,v);
    typedef void (__thiscall *Fn)(void *,const HostView &,int,ITexture *,VPlane *);
    HostSlot<Fn>(a,slot)(a->instance,h,flags,tex,planes);
}
static void __fastcall PopView(Adapter *a,void *,IMatRenderContext *,VPlane *planes) {
    typedef void (__thiscall *Fn)(void *,VPlane *);
    HostSlot<Fn>(a,42)(a->instance,planes);
}
static void __fastcall Matrices(Adapter *a,void *,const CViewSetup &v,VMatrix *m1,VMatrix *m2,VMatrix *m3,VMatrix *m4) {
    HostView h; ToHost(h,v);
    typedef void (__thiscall *Fn)(void *,const HostView &,VMatrix *,VMatrix *,VMatrix *,VMatrix *);
    HostSlot<Fn>(a,52)(a->instance,h,m1,m2,m3,m4);
}
static void __fastcall VisibleFog(Adapter *a,void *,const Vector &pos,const VisOverrideData_t *,VisibleFogVolumeInfo_t *info) {
    typedef void (__thiscall *Fn)(void *,const Vector &,VisibleFogVolumeInfo_t *);
    HostSlot<Fn>(a,10)(a->instance,pos,info);
}
static void __fastcall DrawWorld(Adapter *a,void *,IMatRenderContext *,IWorldRenderList *world,unsigned long flags,float delta) {
    typedef void (__thiscall *Fn)(void *,IWorldRenderList *,unsigned long,float);
    HostSlot<Fn>(a,13)(a->instance,world,flags,delta);
}
static void __fastcall IndexCounts(Adapter *a,void *,WorldListIndicesInfo_t *out,IWorldRenderList *world,unsigned long flags) {
    typedef int (__thiscall *Fn)(void *,IWorldRenderList *,unsigned long);
    int n=HostSlot<Fn>(a,14)(a->instance,world,flags);
    out->m_nTotalIndices=out->m_nMaxBatchIndices=n;
}
static void __fastcall DrawTranslucent(Adapter *a,void *,IMatRenderContext *,IWorldRenderList *world,int *order,int count,unsigned long flags) {
    typedef void (__thiscall *Fn)(void *,IWorldRenderList *,int *,int,unsigned long);
    HostSlot<Fn>(a,19)(a->instance,world,order,count,flags);
}
// SFM exposes one brush pass and no instancing API. Submit instances separately.
static void __fastcall DrawBrush(Adapter *a,void *,IClientEntity *entity,model_t *model,const Vector &origin,const QAngle &angles,DrawBrushModelMode_t mode) {
    if(mode==DBM_DRAW_TRANSLUCENT_ONLY) return;
    static_cast<IVRenderView *>(a->instance)->DrawBrushModel(entity,model,origin,angles,true);
}
static bool __fastcall NeedsFramebuffer(Adapter *,void *,const model_t *) {return false;}
static void __fastcall DrawBrushArray(Adapter *a,void *,IMatRenderContext *,int count,const BrushArrayInstanceData_t *data,int flags) {
    for(int i=0;i<count;i++) {
        Vector origin(0,0,0);
        QAngle angles(0,0,0);
        if(data[i].m_pBrushToWorld) MatrixAngles(*data[i].m_pBrushToWorld,angles,origin);
        DrawBrush(a,NULL,NULL,const_cast<model_t *>(data[i].m_pBrushModel),origin,angles,DBM_DRAW_OPAQUE_ONLY);
    }
}
