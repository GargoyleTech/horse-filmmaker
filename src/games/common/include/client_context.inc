// Inserted into client_bridge.inc within SfmTF. The material system owns the real
// render contexts. Forward AddRef/Release without taking a second reference.
static void __fastcall ReadContextPixels(Adapter *self, void *, int x,int y,int w,int h,unsigned char *bytes,ImageFormat format) {
    typedef void (__thiscall *Fn)(void *,int,int,int,int,unsigned char *,ImageFormat,ITexture *);
    HostSlot<Fn>(self,13)(self->instance,x,y,w,h,bytes,format,NULL);
}
static void __fastcall ContextBatch(Adapter *self,void *,MaterialPrimitiveType_t,int start,int count) {
    typedef void (__thiscall *Fn)(void *,int,int);
    HostSlot<Fn>(self,141)(self->instance,start,count);
}
static void __fastcall ExcludedTextures(Adapter *self,void *,const char *name) {
    typedef void (__thiscall *Fn)(void *,const char *,bool);
    HostSlot<Fn>(self,116)(self->instance,name,false);
}
