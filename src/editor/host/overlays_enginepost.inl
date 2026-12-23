// Included by overlays.cpp inside its anonymous namespace (uses unitClamp,
// loadChannel, storeChannel, channelSlot, overlayTap, colorLookup,
// sampleLookup and problem from there).
//
// DmeEnginePostFXClip: CDmeEnginePostFXClip::ApplyEffect (ifm.dll
// 0x1022be80) binds Engine_Post_dx9 in tool mode with FB = the LDR result
// (_rt_SFM8888Result) and BASETEXTURE = GetBlurTexture() (_rt_SFMBlurTemp),
// draws into _rt_SFMTemp (RGBA16F) and blits the result back. The pixel
// math below follows the retail engine_post_ps20b combo (static TOOL_MODE,
// decoded from platform/shaders/fxc/engine_post_ps20b.vcs) and the combo
// and constant setup of the retail stdshader_dx9.dll draw (0x100168c0).
//
// The blur input: the retail ifm.dll never renders into _rt_SFMBlurTemp.
// Its only writer is CIFMTool::ClearToBlack (0x102c21d0, run at the start
// of every interactive and layoff frame), so the shader always reads
// (0,0,0,0) there. Bloom (amount * blur.rgb) therefore adds nothing, local
// contrast compares against a blurred luminance of 0 and the blurred
// vignette fades toward black. That is reproduced as is: no CPU blur.
struct PostTexture{
    struct Level{int w=0,h=0;std::vector<float> value;};
    bool loaded=false,valid=false,clampS=false,clampT=false;
    std::vector<Level> levels;
};
static PostTexture postNoise,postVignette;
// One channel of a VTF as floats per mip level (raw texel values: both
// samplers are bound without sRGB read). Mips smaller than a DXT block are
// box filtered from the level above instead of decoded.
static const PostTexture *postTexture(PostTexture &tex,const char *path,int channel){
    if(tex.loaded)return tex.valid?&tex:nullptr;
    tex.loaded=true;
    if(!g_pFullFileSystem){problem("filesystem unavailable",path);return nullptr;}
    CUtlBuffer bytes;
    if(!g_pFullFileSystem->ReadFile(path,nullptr,bytes) && !g_pFullFileSystem->ReadFile(path,"PLATFORM",bytes)){
        problem("missing engine post texture",path);return nullptr;
    }
    std::unique_ptr<IVTFTexture,decltype(&DestroyVTFTexture)> vtf(CreateVTFTexture(),DestroyVTFTexture);
    if(!vtf || !vtf->Unserialize(bytes)){problem("invalid engine post texture",path);return nullptr;}
    if(vtf->Width()<=0 || vtf->Height()<=0 || vtf->Width()>4096 || vtf->Height()>4096 || vtf->Depth()!=1 || vtf->FaceCount()!=1){
        problem("unsupported engine post texture",path);return nullptr;
    }
    const int flags=vtf->Flags();
    tex.clampS=(flags&TEXTUREFLAGS_CLAMPS)!=0;
    tex.clampT=(flags&TEXTUREFLAGS_CLAMPT)!=0;
    const int mips=(flags&TEXTUREFLAGS_NOMIP)?1:MAX(1,vtf->MipCount());
    const bool compressed=ImageLoader::IsCompressed(vtf->Format());
    std::vector<unsigned char> rgba;
    for(int level=0;level<mips;++level){
        int w=0,h=0,d=0;
        vtf->ComputeMipLevelDimensions(level,&w,&h,&d);
        if(w<=0 || h<=0)break;
        PostTexture::Level out;
        out.w=w;out.h=h;out.value.resize(size_t(w)*h);
        if(level>0 && compressed && (w<4 || h<4)){
            const auto &up=tex.levels.back();
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){
                const int x0=MIN(2*x,up.w-1),x1=MIN(2*x+1,up.w-1),y0=MIN(2*y,up.h-1),y1=MIN(2*y+1,up.h-1);
                out.value[size_t(y)*w+x]=.25f*(up.value[size_t(y0)*up.w+x0]+up.value[size_t(y0)*up.w+x1]+
                                               up.value[size_t(y1)*up.w+x0]+up.value[size_t(y1)*up.w+x1]);
            }
        }else{
            rgba.resize(size_t(w)*h*4);
            if(!ImageLoader::ConvertImageFormat(vtf->ImageData(0,0,level),vtf->Format(),rgba.data(),IMAGE_FORMAT_RGBA8888,w,h)){
                if(level==0){problem("engine post texture decode failed",path);return nullptr;}
                break;
            }
            for(size_t i=0;i<out.value.size();++i)out.value[i]=rgba[4*i+channel]*(1.f/255.f);
        }
        tex.levels.push_back(std::move(out));
    }
    tex.valid=!tex.levels.empty();
    return tex.valid?&tex:nullptr;
}
// Bilinear tap of one mip level, wrapped or clamped per the VTF flags.
static float postSample(const PostTexture &t,int level,float u,float v){
    if(!std::isfinite(u) || !std::isfinite(v))return 0.f;
    const auto &l=t.levels[level];
    const auto col=overlayTap(double(u)*l.w-.5,l.w,t.clampS);
    const auto row=overlayTap(double(v)*l.h-.5,l.h,t.clampT);
    const float *r0=l.value.data()+size_t(row.first)*l.w,*r1=l.value.data()+size_t(row.second)*l.w;
    const float upper=r0[col.first]+col.fraction*(r0[col.second]-r0[col.first]);
    const float lower=r1[col.first]+col.fraction*(r1[col.second]-r1[col.first]);
    return upper+row.fraction*(lower-upper);
}
// Default sampler state: linear min/mag, point mip (nearest level) from
// the larger screen-space footprint in level-0 texels.
static int postLevel(const PostTexture &t,float texelsPerPixel){
    if(!(texelsPerPixel>1.f))return 0;
    const float lod=std::floor(std::log2(texelsPerPixel)+.5f);
    const int last=int(t.levels.size())-1;
    return lod>=float(last)?last:int(lod);
}
// HLSL smoothstep as compiled (rcp of end-start, mul_sat): equal ends step
// at start, and x==start gives 0.
static float postSmoothStep(float start,float end,float x){
    float s;
    if(end==start)s=x>start?1.f:0.f;
    else s=unitClamp((x-start)/(end-start));
    return s*s*(3.f-2.f*s);
}
static float srgbGammaToLinear(float x){
    return x<=.04045f?x*(1.f/12.92f):std::pow((x+.055f)*(1.f/1.055f),2.4f);
}
// Attribute values with the OnConstruction defaults (dmeenginepostfxclip.cpp).
struct EnginePostParams{
    bool localContrast=true,blurredVignette=false,desaturate=false,tvGamma=false,vignette=true,noise=true;
    float lcScale=.5f,lcStart=.7f,lcEnd=1.f,lcEdge=0.f,bvScale=0.f,desaturation=0.f,ccWeight=1.f,noiseScale=1.f;
    bool finite=true;
};
static EnginePostParams enginePostParams(CDmElement *fx){
    EnginePostParams p;
    p.localContrast=fx->GetValue<bool>("localContrast",true);
    p.blurredVignette=fx->GetValue<bool>("blurredVignette",false);
    p.desaturate=fx->GetValue<bool>("Desaturation Enable",false);
    p.tvGamma=fx->GetValue<bool>("TVGamma",false);
    p.vignette=fx->GetValue<bool>("vignette",true);
    p.noise=fx->GetValue<bool>("noise",true);
    p.lcScale=fx->GetValue<float>("localContrastScale",.5f);
    p.lcStart=fx->GetValue<float>("localContrastVignetteStart",.7f);
    p.lcEnd=fx->GetValue<float>("localContrastVignetteEnd",1.f);
    p.lcEdge=fx->GetValue<float>("localContrastEdgeScale",0.f);
    p.bvScale=fx->GetValue<float>("blurredVignetteScale",0.f);
    p.desaturation=fx->GetValue<float>("Desaturation",0.f);
    p.ccWeight=fx->GetValue<float>("colorCorrectionWeight",1.f);
    p.noiseScale=fx->GetValue<float>("noiseScale",1.f);
    for(float v:{p.lcScale,p.lcStart,p.lcEnd,p.lcEdge,p.bvScale,p.desaturation,p.ccWeight,p.noiseScale})
        if(!std::isfinite(v))p.finite=false;
    return p;
}
// Combo gates of the retail draw: local contrast (and the blurred vignette
// inside it), desaturation replacing color correction, vignette, noise only
// with a positive scale on a target at least 720 rows high, TV gamma.
// Bloom and the local contrast midtone mask never change the image here.
static bool enginePostNoise(const EnginePostParams &p,int height){
    return p.noise && p.noiseScale>0.f && (height<0 || height>=720);
}
static bool enginePostActive(const EnginePostParams &p,int height){
    if(!p.finite)return false;
    if(p.localContrast && (p.lcScale!=0.f || p.lcEdge!=0.f || (p.blurredVignette && p.bvScale!=0.f)))return true;
    if(p.desaturate || p.ccWeight!=0.f)return true;
    return p.vignette || p.tvGamma || enginePostNoise(p,height);
}
static bool enginePostActive(CDmElement *fx){
    return enginePostActive(enginePostParams(fx),-1);
}
template<class Channel>
static void enginePost(CDmElement *fx,DmeTime_t time,int width,int height,Channel *pixels,int renderHeight){
    const auto p=enginePostParams(fx);
    if(!enginePostActive(p,renderHeight))return;
    // Resolve loads the lookup named by colorCorrectionTexture; the
    // OnConstruction placeholder "filename" fails to load and leaves the
    // identity table, as does an empty name (no warning for either).
    const unsigned char *lut=nullptr;
    if(!p.desaturate && p.ccWeight!=0.f){
        const char *name=fx->GetValueString("colorCorrectionTexture");
        lut=colorLookup(name && strcmp(name,"filename")?name:"");
    }
    const float lookupWeight=p.ccWeight>0?p.ccWeight:0.f,baseWeight=1.f-p.ccWeight;
    const PostTexture *vignette=p.vignette?postTexture(postVignette,"materials/dev/vignette.vtf",0):nullptr;
    const PostTexture *noise=enginePostNoise(p,renderHeight)?postTexture(postNoise,"materials/dev/noise_post.vtf",1):nullptr;
    // $TOOLTIME is the effect's media time; the draw uploads it modulo 1000.
    const float seconds=time.GetSeconds();
    const float t=seconds-float(int(seconds*.001f))*1000.f;
    const float desaturation=unitClamp(p.desaturation);
    int level0=0,level1=0;
    float noiseW=1,noiseH=1;
    if(noise){
        noiseW=float(noise->levels[0].w);noiseH=float(noise->levels[0].h);
        level0=postLevel(*noise,MAX(10.f*noiseW/width,10.f*noiseH/height));
        level1=postLevel(*noise,MAX(20.f*noiseH/width,20.f*noiseW/height));
    }
    // The noise texel coordinates of two rows (a 2x2 quad row pair). The
    // final dependent fetch takes its mip from their quad differences, as
    // the GPU does; helper pixels past the edge are evaluated the same way.
    const int span=width+(width&1);
    std::vector<float> quad[2]={std::vector<float>(noise?size_t(span)*2:0),std::vector<float>(noise?size_t(span)*2:0)};
    auto firstNoise=[&](int x,int y,float *out){
        const float u=(x+.5f)/width,v=(y+.5f)/height;
        out[0]=postSample(*noise,level0,u*10.f+t,v*10.f+t);
        out[1]=postSample(*noise,level1,v*20.f-t,u*20.f-t);
    };
    for(int y=0;y<height;++y){
        const int pair=y&1;
        if(noise && !pair)for(int r=0;r<2;++r)for(int x=0;x<span;++x)firstNoise(x,y+r,quad[r].data()+2*x);
        const float v=(y+.5f)/height;
        Channel *px=pixels+size_t(3)*y*width;
        for(int x=0;x<width;++x,px+=3){
            float c[3];
            for(int k=0;k<3;++k)c[k]=loadChannel(px[channelSlot<Channel>(k)]);
            const float u=(x+.5f)/width;
            if(p.localContrast){
                const float lum=c[0]*.299f+c[1]*.587f+c[2]*.114f;
                const float dx=2.f*u-1.f,dy=2.f*v-1.f;
                const float edge=postSmoothStep(p.lcStart,p.lcEnd,std::sqrt(dx*dx+dy*dy));
                const float mask=p.lcScale+edge*(p.lcEdge-p.lcScale);
                // Blurred luminance (blur alpha) is 0; a negative mask may
                // darken by at most 1.
                const float add=MAX(mask*lum,mask>=0.f?0.f:-1.f);
                for(float &channel:c)channel+=add;
                if(p.blurredVignette){
                    const float fade=edge*p.bvScale;
                    for(float &channel:c)channel-=fade*channel;
                }
            }
            if(p.desaturate){
                const float lum=unitClamp(c[0]*.3f+c[1]*.59f+c[2]*.11f);
                for(float &channel:c){const float s=unitClamp(channel);channel=s+desaturation*(lum-s);}
            }else if(lut){
                float mapped[3];
                sampleLookup(lut,c,mapped);
                for(int k=0;k<3;++k)c[k]=c[k]*baseWeight+mapped[k]*lookupWeight;
            }
            if(vignette){
                const float f=unitClamp(postSample(*vignette,0,u,v)*.55f+.46f);
                for(float &channel:c)channel*=f;
            }
            if(noise){
                const float *row=quad[pair].data(),*top=quad[0].data(),*bottom=quad[1].data();
                const int x0=x&~1;
                const float ddx0=(row[2*(x0+1)]-row[2*x0])*noiseW,ddx1=(row[2*(x0+1)+1]-row[2*x0+1])*noiseH;
                const float ddy0=(bottom[2*x]-top[2*x])*noiseW,ddy1=(bottom[2*x+1]-top[2*x+1])*noiseH;
                const float footprint=std::sqrt(MAX(ddx0*ddx0+ddx1*ddx1,ddy0*ddy0+ddy1*ddy1));
                const float texel=postSample(*noise,postLevel(*noise,footprint),row[2*x],row[2*x+1]);
                const float lum=unitClamp(c[0]*.2125f+c[1]*.7154f+c[2]*.0721f);
                const float scale=.2f+.8f*unitClamp(std::pow(1.f-lum,12.f));
                const float grain=(texel*.3f-.15f)*p.noiseScale*scale;
                for(float &channel:c)channel+=grain;
            }
            if(p.tvGamma){
                // ps2.x pow is exp(log|x|): negative linear values mirror.
                for(float &channel:c)channel=std::pow(std::fabs(srgbGammaToLinear(channel)),.4f);
            }
            for(int k=0;k<3;++k)px[channelSlot<Channel>(k)]=storeChannel<Channel>(c[k]);
        }
    }
}
