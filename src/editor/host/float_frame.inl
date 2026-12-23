// The retail PFM writer walks the D3D surface in readback order. Keep
// unclipped RGB from the final combine and alpha from the preceding
// accumulation. They are independent outputs, even for the same frame.
bool QtFloatOutputAvailable(){
    return filmResolve.floatOutput();
}
struct FloatFrame {
    std::vector<float> rgb,depth,rgba,passes;
    unsigned mask=0;
    enum Surface { Beauty,Accum,Albedo,AO,Normals,SurfaceCount };
    struct Transfer {void *surface=nullptr;bool pending=false;};
    Transfer transfers[SurfaceCount];
    float farZ=0;
    bool async=false;
    unsigned mapped=0,busy=0;
    struct Api {
        using Queue=bool (*)(void **,int,int);
        using Map=int (*)(void *,const float **,int *,bool);
        using End=bool (*)(void *,bool);
        HMODULE dll=GetModuleHandleW(L"shaderapidx9.dll");
        Queue queue=reinterpret_cast<Queue>(GetProcAddress(dll,"SFMQueueFilmFloat"));
        Map map=reinterpret_cast<Map>(GetProcAddress(dll,"SFMMapFilmFloat"));
        End end=reinterpret_cast<End>(GetProcAddress(dll,"SFMEndFilmFloat"));
    };
    static const Api &api(){static const Api binding;return binding;}
    bool queued()const{
        for(const auto &t:transfers)if(t.pending)return true;
        return false;
    }
    bool queue(IMatRenderContext *ctx,ITexture *target,int w,int h,Surface kind,float zFar=0){
        if(!async || !target || !api().queue || !api().map || !api().end)return false;
        RenderProfile::Scope timer(RenderProfile::Readback,true);
        auto &t=transfers[kind];
        ctx->PushRenderTargetAndViewport(target,0,0,w,h);
        t.pending=api().queue(&t.surface,w,h);
        ctx->PopRenderTargetAndViewport();
        if(kind==Normals)farZ=zFar;
        if(!t.pending)async=false;
        return t.pending;
    }
    static bool normalPixel(const float *p,float *normal,float *depth,size_t n,float zFar){
        if(!IsFinite(p[0]) || !IsFinite(p[1]) || !IsFinite(p[2]) || !IsFinite(p[3]))return false;
        const float length2=p[0]*p[0]+p[1]*p[1]+p[2]*p[2];
        const bool valid=p[3]>0 && p[3]<1 && length2>1e-6f;
        if(depth)depth[n]=valid?p[3]*zFar:0;
        if(normal){
            const float scale=valid?1.f/sqrtf(length2):0;
            for(int c=0;c<3;++c)normal[3*n+c]=p[c]*scale;
        }
        return true;
    }
    bool unpack(int kind,const float *data,int pitch,int w,int h){
        if(!data || pitch<w*16 || (pitch&3))return false;
        auto color=kind==Beauty?rgb.data():kind==Albedo?layer(Exr::Albedo):kind==Accum?sharp():nullptr;
        auto scalar=kind==AO?layer(Exr::AO):kind==Accum && !depth.empty()?depth.data():nullptr;
        auto normal=layer(Exr::Normal),linearDepth=layer(Exr::LinearDepth);
        for(int y=0;y<h;++y){
            auto p=data+size_t(y)*(pitch/4);
            size_t n=size_t(y)*w;
            for(int x=0;x<w;++x,p+=4,++n){
                if(kind==Normals){
                    if(!normalPixel(p,normal,linearDepth,n,farZ))return false;
                    continue;
                }
                if(color){
                    if(!IsFinite(p[0]) || !IsFinite(p[1]) || !IsFinite(p[2]))return false;
                    memcpy(color+3*n,p,3*sizeof(float));
                }
                if(scalar){
                    float value=p[kind==AO?0:3];
                    if(!IsFinite(value))return false;
                    scalar[n]=value;
                }
            }
        }
        return true;
    }
    // A successful map must always be unlocked, even after a bad pixel.
    int finish(int w,int h,bool wait){
        for(int i=0;i<SurfaceCount;++i){
            auto &t=transfers[i];
            if(!t.pending)continue;
            RenderProfile::Scope timer(RenderProfile::Readback,true);
            const float *data=nullptr;int pitch=0;
            int state=api().map(t.surface,&data,&pitch,wait);
            if(!state){++busy;return 0;}
            if(state<0)return -1;
            bool ok=unpack(i,data,pitch,w,h);
            t.pending=false;
            if(!api().end(t.surface,false) || !ok)return -1;
            ++mapped;
        }
        return 1;
    }
    float *layer(int i){
        return mask&Exr::bit(i)?passes.data()+rgb.size()/3*Exr::channels(mask,i):nullptr;
    }
    float *sharp(){
        auto pre=layer(Exr::PreBloom);
        return pre?pre:layer(Exr::Bloom);
    }
    // Float beauty uses SFM's extended sRGB transfer. Separate bloom
    // before display-space compositing, keeping values above white.
    void splitLighting(){
        auto linear=layer(Exr::Linear),bloom=layer(Exr::Bloom);
        if(!linear && !bloom)return;
        auto pre=sharp();
        for(size_t i=0;i<rgb.size();++i){
            float x=rgb[i];
            float y=x<=.04045f?x/12.92f:powf((x+.055f)/1.055f,2.4f);
            if(linear)linear[i]=y;
            if(bloom)bloom[i]=MAX(0.f,y-pre[i]);
        }
    }
    bool active()const{return !rgb.empty() || !depth.empty();}
    void release(){
        if(mapped || busy)if(auto f=fopen("sfm-movie.log","a")){
            fprintf(f,"[SFM canvas] mapped %u float surfaces, deferred %u busy reads\n",mapped,busy);
            fclose(f);
        }
        for(auto &t:transfers){
            if(t.surface)api().end(t.surface,true);
            t={};
        }
        mapped=busy=0;async=false;
        mask=0;
        for(auto p:{&rgb,&depth,&rgba,&passes})std::vector<float>().swap(*p);
    }
    void begin(const EditorRequest &r,int w,int h,int bw,int bh,bool camera){
        size_t n=size_t(w)*h;
        rgb.resize(r.floatColor?n*3:0);
        depth.resize(r.depth?n:0);
        mask=r.exrPasses;
        passes.resize(n*Exr::channels(mask));
        if(camera && active() && !async)rgba.resize(size_t(bw)*bh*4);
    }
    bool readSurface(IMatRenderContext *ctx,ITexture *target,int bw,int bh){
        if(!target)return false;
        if(rgba.size()!=size_t(bw)*bh*4){
            try{rgba.resize(size_t(bw)*bh*4);}catch(const std::bad_alloc &){return false;}
        }
        // ReadPixelsAndStretch returns void, including on a lost device.
        // Leave a sentinel in every component to detect incomplete reads.
        memset(rgba.data(),0xff,rgba.size()*sizeof(float));
        Rect_t rect={0,0,bw,bh};
        ctx->PushRenderTargetAndViewport(target,0,0,bw,bh);
        {
            RenderProfile::Scope timer(RenderProfile::Readback,true);
            ctx->ReadPixelsAndStretch(&rect,&rect,reinterpret_cast<unsigned char*>(rgba.data()),IMAGE_FORMAT_RGBA32323232F,0);
        }
        ctx->PopRenderTargetAndViewport();
        return true;
    }
    bool read(IMatRenderContext *ctx,ITexture *target,int bw,int bh,int width,int height,
              const PosterTile &tile,int strideX,int strideY,int scale,float *dest,int channels,int source=0,float multiplier=1.f){
        if(!dest)return true;
        if(!readSurface(ctx,target,bw,bh))return false;
        int dx=tile.dstX/scale,dy=tile.dstY/scale;
        int cols=MIN(width-dx,strideX/scale),rows=MIN(height-dy,strideY/scale);
        if(cols<=0 || rows<=0 || cols*scale+tile.bleed>bw || rows*scale+tile.bleed>bh)return false;
        float inv=1.f/(scale*scale);
        for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){
            float sum[3]={};
            for(int j=0;j<scale;++j){
                auto p=rgba.data()+4*(size_t(y*scale+j+tile.bleed)*bw+x*scale+tile.bleed)+source;
                for(int i=0;i<scale;++i,p+=4)for(int c=0;c<channels;++c)sum[c]+=p[c];
            }
            for(int c=0;c<channels;++c){
                if(!IsFinite(sum[c]))return false;
                dest[(size_t(y+dy)*width+x+dx)*channels+c]=sum[c]*inv*multiplier;
            }
        }
        return true;
    }
};
