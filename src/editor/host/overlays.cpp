#include "overlays.h"
#include "movie_host.h"
#include "movieobjects/dmeclip.h"
#include "tier1/KeyValues.h"
#include "tier1/utlbuffer.h"
#include "filesystem.h"
#include "vtf/vtf.h"
#include "valvefont.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cwctype>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

namespace {
struct Surface {
    std::string name;
    int w=0,h=0;
    bool translucent=false,clampS=false,clampT=false;
    int count=1,first=0,current=-1;
    float rate=0;
    bool noWrap=false,animated=false;
    ImageFormat format=IMAGE_FORMAT_UNKNOWN;
    size_t stride=0;
    std::vector<unsigned char> encoded,rgba;
    int frameAt(float seconds,float delta=0)const{
        if(!animated || count<=1)return first;
        auto index=[&](float time){
            const float position=rate*(time>0?time:0);
            return std::isfinite(position)?int(std::fmod(double(position),double(count))):0;
        };
        const int currentFrame=index(seconds);
        // Stock client 0x1000f120 only overrides the sample that wraps.
        if(noWrap && index(seconds-delta)>currentFrame)return count-1;
        return currentFrame;
    }
    bool select(int index){
        if(index<0 || index>=count)return false;
        if(index==current)return true;
        if(encoded.empty())return false;
        if(!ImageLoader::ConvertImageFormat(encoded.data()+stride*index,format,
                rgba.data(),IMAGE_FORMAT_RGBA8888,w,h))return false;
        current=index;
        return true;
    }
};
bool problem(const char *why,const char *name) {
    Warning("SFM overlay: %s (%s)\n",why,name);
    if(auto file=fopen("sfm-movie.log","a")) {
        fprintf(file,"SFM overlay: %s (%s)\n",why,name);
        fclose(file);
    }
    return false;
}
std::string materialPath(const char *name,const char *suffix) {
    if(!name || !*name) return {};
    std::string rel(name);
    for(char &c:rel) if(c=='\\') c='/';
    if(rel.front()=='/' || rel.find(':')!=std::string::npos || rel.find("..")!=std::string::npos) return {};
    if(rel.size()>=4 && !_stricmp(rel.c_str()+rel.size()-4,suffix)) rel.resize(rel.size()-4);
    return "materials/"+rel+suffix;
}
// AnimatedTexture binds a frame on the base texture using the game clock.
// It does not restart at the overlay's in point like scrolling UVs do.
static void readAnimation(KeyValues *material,Surface &surface){
    int first=material->GetInt("$frame",0);
    surface.first=first<0?0:first%surface.count;
    auto proxies=material->FindKey("Proxies");
    if(!proxies || surface.count==1)return;
    for(auto p=proxies->GetFirstTrueSubKey();p;p=p->GetNextTrueSubKey()){
        if(_stricmp(p->GetName(),"AnimatedTexture") ||
           _stricmp(p->GetString("animatedTextureVar",""),"$basetexture") ||
           _stricmp(p->GetString("animatedTextureFrameNumVar",""),"$frame"))continue;
        float fps=p->GetFloat("animatedTextureFrameRate",15.f);
        if(!std::isfinite(fps) || fps<0)continue;
        surface.animated=true;
        surface.rate=fps;
        surface.noWrap=p->GetInt("animationNoWrap",0)!=0;
    }
}
// Keep only the original top mip of animated frames and one RGBA buffer.
// IVTFTexture and its backing file are released after loading.
bool readSurface(const std::string &path, Surface &out,bool report=true) {
    if(!g_pFullFileSystem) return report && problem("filesystem unavailable",path.c_str());
    KeyValues::AutoDelete material(new KeyValues("overlay"));
    if(!material->LoadFromFile(g_pFullFileSystem,path.c_str()) &&
       !material->LoadFromFile(g_pFullFileSystem,path.c_str(),"PLATFORM"))
        return report && problem("missing VMT",path.c_str());
    if(_stricmp(material->GetName(),"UnlitGeneric"))
        return report && problem("unsupported overlay shader",path.c_str());
    auto texture=materialPath(material->GetString("$basetexture"),".vtf");
    if(texture.empty()) return report && problem("invalid base texture",path.c_str());
    CUtlBuffer bytes;
    if(!g_pFullFileSystem->ReadFile(texture.c_str(),nullptr,bytes) &&
       !g_pFullFileSystem->ReadFile(texture.c_str(),"PLATFORM",bytes))
        return report && problem("missing VTF",texture.c_str());
    std::unique_ptr<IVTFTexture,decltype(&DestroyVTFTexture)> vtf(CreateVTFTexture(),DestroyVTFTexture);
    if(!vtf || !vtf->Unserialize(bytes,true))return report && problem("invalid VTF",texture.c_str());
    const int w=vtf->Width(),h=vtf->Height(),count=vtf->FrameCount();
    if(w<=0 || h<=0 || w>8192 || h>8192 || count<=0 || vtf->Depth()!=1 ||
       vtf->FaceCount()!=1 || vtf->MipCount()<1)
        return report && problem("unsupported texture dimensions",texture.c_str());
    const int stride=vtf->ComputeMipSize(0);
    if(stride<=0 || size_t(stride)*count>size_t(bytes.TellPut()))
        return report && problem("truncated animation frames",texture.c_str());
    bytes.SeekGet(CUtlBuffer::SEEK_HEAD,0);
    if(!vtf->Unserialize(bytes) || vtf->Width()!=w || vtf->Height()!=h || vtf->FrameCount()!=count)
        return report && problem("invalid VTF data",texture.c_str());
    Surface surface;
    surface.w=w;surface.h=h;surface.count=count;
    surface.format=vtf->Format();surface.stride=stride;
    surface.translucent=material->GetBool("$translucent");
    surface.clampS=(vtf->Flags() & TEXTUREFLAGS_CLAMPS)!=0;
    surface.clampT=(vtf->Flags() & TEXTUREFLAGS_CLAMPT)!=0;
    readAnimation(material,surface);
    surface.rgba.resize(size_t(w)*h*4);
    if(count==1){
        if(!ImageLoader::ConvertImageFormat(vtf->ImageData(0,0,0),surface.format,
            surface.rgba.data(),IMAGE_FORMAT_RGBA8888,w,h))
            return report && problem("texture decode failed",texture.c_str());
        surface.current=0;
    }else{
        surface.encoded.resize(size_t(stride)*count);
        for(int i=0;i<count;++i)
            memcpy(surface.encoded.data()+size_t(i)*stride,vtf->ImageData(i,0,0),stride);
    }
    surface.name=path;
    out=std::move(surface);
    return true;
}

static Surface cache[2],previewSurface;
Surface *cachedSurface(const std::string &path) {
    static unsigned next=0;
    for(auto &entry:cache) if(entry.name==path) return &entry;
    auto &entry=cache[next++%2];
    // Camera-less slugs must remain usable with a minimal game search path.
    // Prefer a mounted replacement material when one is available.
    const bool black=!_stricmp(path.c_str(),"materials/vgui/black.vmt");
    if(readSurface(path,entry,!black))return &entry;
    if(!black)return nullptr;
    entry=Surface{};
    entry.name=path;entry.w=entry.h=1;entry.current=0;
    entry.rgba={0,0,0,255};
    return &entry;
}

// Sample in texture pixels. With the half-texel inset in ApplyEffect
// the two end points are the centers of the first and last source texels.
struct OverlayTap {int first,second;float fraction;};
static OverlayTap overlayTap(double coord,int size,bool clampEdge){
    if(size<=1)return {0,0,0};
    if(clampEdge){
        if(coord<=0)return {0,0,0};
        if(coord>=size-1)return {size-1,size-1,0};
    }else if(coord<0 || coord>=size){
        coord=std::fmod(coord,double(size));
        if(coord<0)coord+=size;
        if(coord>=size)coord=0;
    }
    int first=int(coord);
    return {first,first+1<size?first+1:0,float(coord-first)};
}

// Output pixels per pixel of the size that effects are laid out for.
struct OverlayScale{
    double x=1,y=1;
    bool none()const{return x==1 && y==1;}
};

// Screen-space FX clips (CMovieDoc::RenderEffectsFromClip). Retail runs
// them on _rt_SFM8888Result: a point-sampled, edge-clamped target in the
// back buffer format holding display values. The byte path matches that.
// The float path clamps only what these LDR effects read, so HDR export
// values survive where the retail math allows it.
static float unitClamp(float v){return v>0?(v<1?v:1.f):0.f;}
template<class Channel> static float loadChannel(Channel v){
    if constexpr(std::is_same<Channel,float>::value)return v;
    else return v*(1.f/255.f);
}
template<class Channel> static Channel storeChannel(float v){
    if constexpr(std::is_same<Channel,float>::value)return v;
    else return static_cast<Channel>(unitClamp(v)*255.f+.5f);
}
// Bytes are BGR, floats are RGB. Index k is red, green, blue.
template<class Channel> static constexpr int channelSlot(int k){
    return std::is_same<Channel,float>::value?k:2-k;
}

// CDmeColorCorrectionFXClip::Resolve: AddLookup starts from the
// ResetLookup identity (ConvertToColor24 of RGBX5551), then LoadLookup
// replaces it with a 32x32x32 color24 .raw file read from GAME. A missing
// or wrongly sized file leaves the identity table (warned once).
// Keyed by name with no eviction, so every lookup a frame stack uses is
// read and warned about once per export (ResetOverlaySurfaces clears it).
static const int kLookupSize=32;
struct ColorLookup{std::vector<unsigned char> rgb;};
static std::map<std::string,ColorLookup> lookups;
static const unsigned char *colorLookup(const char *name){
    const std::string key=name?name:"";
    auto found=lookups.find(key);
    if(found!=lookups.end())return found->second.rgb.data();
    auto &entry=lookups[key];
    entry.rgb.resize(size_t(kLookupSize)*kLookupSize*kLookupSize*3);
    for(int b=0,i=0;b<kLookupSize;++b)for(int g=0;g<kLookupSize;++g)for(int r=0;r<kLookupSize;++r,i+=3){
        entry.rgb[i]=static_cast<unsigned char>((r<<3)|(r>>2));
        entry.rgb[i+1]=static_cast<unsigned char>((g<<3)|(g>>2));
        entry.rgb[i+2]=static_cast<unsigned char>((b<<3)|(b>>2));
    }
    if(key.empty())return entry.rgb.data();
    std::string rel(key);
    for(char &c:rel)if(c=='\\')c='/';
    // Game-relative paths only (the property picker stores them that way).
    // Never resolve drive, rooted or UNC paths from session data.
    if(rel.front()=='/' || rel.find(':')!=std::string::npos || rel.find("..")!=std::string::npos){
        problem("invalid color correction lookup path",key.c_str());
        return entry.rgb.data();
    }
    CUtlBuffer bytes;
    if(!g_pFullFileSystem || !g_pFullFileSystem->ReadFile(rel.c_str(),"GAME",bytes)){
        problem("missing color correction lookup",key.c_str());
        return entry.rgb.data();
    }
    if(size_t(bytes.TellMaxPut())!=entry.rgb.size()){
        problem("color correction lookup has bad size",key.c_str());
        return entry.rgb.data();
    }
    memcpy(entry.rgb.data(),bytes.Base(),entry.rgb.size());
    return entry.rgb.data();
}
// colorcorrection_ps2x: tex3D at c*31/32+0.5/32 on a linear-filtered,
// clamped 32^3 volume, i.e. trilinear between grid points c*31.
static void sampleLookup(const unsigned char *lut,const float in[3],float out[3]){
    int base[3];float f[3];
    for(int k=0;k<3;++k){
        const float p=unitClamp(in[k])*(kLookupSize-1);
        int i=int(p);
        if(i>kLookupSize-2)i=kLookupSize-2;
        base[k]=i;f[k]=p-i;
    }
    auto at=[&](int r,int g,int b,int c){
        return float(lut[3*((size_t(base[2]+b)*kLookupSize+base[1]+g)*kLookupSize+base[0]+r)+c]);
    };
    for(int c=0;c<3;++c){
        float x00=at(0,0,0,c)+f[0]*(at(1,0,0,c)-at(0,0,0,c));
        float x10=at(0,1,0,c)+f[0]*(at(1,1,0,c)-at(0,1,0,c));
        float x01=at(0,0,1,c)+f[0]*(at(1,0,1,c)-at(0,0,1,c));
        float x11=at(0,1,1,c)+f[0]*(at(1,1,1,c)-at(0,1,1,c));
        float y0=x00+f[1]*(x10-x00),y1=x01+f[1]*(x11-x01);
        out[c]=(y0+f[2]*(y1-y0))*(1.f/255.f);
    }
}
// CDmeColorCorrectionFXClip::ApplyEffect: ResetLookupWeights, then the
// clip lookup gets weight (SetLookupWeight only raises it from 0) and the
// default (unmodified) term gets 1-weight.
static bool colorCorrectionActive(CDmElement *fx){
    const float weight=fx->GetValue<float>("weight",1.f);
    return std::isfinite(weight) && weight!=0;
}
template<class Channel>
static void colorCorrect(CDmElement *fx,int width,int height,Channel *pixels){
    if(!colorCorrectionActive(fx))return;
    const float weight=fx->GetValue<float>("weight",1.f);
    const float lookupWeight=weight>0?weight:0.f,baseWeight=1.f-weight;
    const auto lut=colorLookup(fx->GetValueString("filename"));
    for(size_t i=0,n=size_t(width)*height;i<n;++i){
        Channel *p=pixels+3*i;
        float in[3],mapped[3];
        for(int k=0;k<3;++k)in[k]=loadChannel(p[channelSlot<Channel>(k)]);
        sampleLookup(lut,in,mapped);
        for(int k=0;k<3;++k)p[channelSlot<Channel>(k)]=storeChannel<Channel>(in[k]*baseWeight+mapped[k]*lookupWeight);
    }
}

// CDmeHSLGrainFXClip binds $GRAIN "Effects/FilmScan256" (wrapped,
// bilinear, raw values) in hsl_filmgrain_pass1.
struct GrainTexture{bool loaded=false,valid=false;int w=0,h=0;std::vector<unsigned char> rgba;};
static GrainTexture grain;
static const GrainTexture *grainTexture(){
    if(grain.loaded)return grain.valid?&grain:nullptr;
    grain.loaded=true;
    const char *path="materials/Effects/FilmScan256.vtf";
    if(!g_pFullFileSystem){problem("filesystem unavailable",path);return nullptr;}
    CUtlBuffer bytes;
    if(!g_pFullFileSystem->ReadFile(path,nullptr,bytes) && !g_pFullFileSystem->ReadFile(path,"PLATFORM",bytes)){
        problem("missing HSL grain texture",path);return nullptr;
    }
    std::unique_ptr<IVTFTexture,decltype(&DestroyVTFTexture)> vtf(CreateVTFTexture(),DestroyVTFTexture);
    if(!vtf || !vtf->Unserialize(bytes)){problem("invalid HSL grain texture",path);return nullptr;}
    const int w=vtf->Width(),h=vtf->Height();
    if(w<=0 || h<=0 || w>4096 || h>4096 || vtf->Depth()!=1 || vtf->FaceCount()!=1){
        problem("unsupported HSL grain texture",path);return nullptr;
    }
    grain.rgba.resize(size_t(w)*h*4);
    if(!ImageLoader::ConvertImageFormat(vtf->ImageData(0,0,0),vtf->Format(),grain.rgba.data(),IMAGE_FORMAT_RGBA8888,w,h)){
        grain.rgba.clear();problem("HSL grain texture decode failed",path);return nullptr;
    }
    grain.w=w;grain.h=h;grain.valid=true;
    return &grain;
}
// common_ps_fxc.h RGBtoHSL / HueToRGB / HSLtoRGB.
static void rgbToHsl(const float c[3],float hsl[3]){
    const float mx=MAX(c[0],MAX(c[1],c[2])),mn=MIN(c[0],MIN(c[1],c[2]));
    float h=0,s=0;
    const float l=(mx+mn)/2.f;
    if(mx!=mn){
        const float delta=mx-mn;
        s=l<.5f?delta/(mx+mn):delta/(2.f-mx-mn);
        if(c[0]==mx)h=(c[1]-c[2])/delta;
        else if(c[1]==mx)h=2.f+(c[2]-c[0])/delta;
        else h=4.f+(c[0]-c[1])/delta;
        h*=60.f;
        if(h<0.f)h+=360.f;
        h/=360.f;
    }
    hsl[0]=h;hsl[1]=s;hsl[2]=l;
}
static float hueToRgb(float v1,float v2,float vH){
    vH=std::fmod(vH+1.f,1.f);
    if(6.f*vH<1.f)return v1+(v2-v1)*6.f*vH;
    if(2.f*vH<1.f)return v2;
    if(3.f*vH<2.f)return v1+(v2-v1)*((2.f/3.f)-vH)*6.f;
    return v1;
}
static void hslToRgb(const float hsl[3],float out[3]){
    const float h=hsl[0],s=hsl[1],l=hsl[2];
    if(s==0){out[0]=out[1]=out[2]=l;return;}
    const float v2=l<.5f?l*(1.f+s):(l+s)-(s*l),v1=2.f*l-v2;
    out[0]=hueToRgb(v1,v2,h+1.f/3.f);
    out[1]=hueToRgb(v1,v2,h);
    out[2]=hueToRgb(v1,v2,h-1.f/3.f);
}
static bool hslGrainActive(CDmElement *fx){
    const float h=fx->GetValue<float>("hue"),s=fx->GetValue<float>("saturation"),l=fx->GetValue<float>("lightness",.075f);
    return std::isfinite(h) && std::isfinite(s) && std::isfinite(l) && (h!=0 || s!=0 || l!=0);
}
// CDmeHSLGrainFXClip::ApplyEffect: pass 1 converts the point-sampled
// result to HSL and adds grain*2-1 scaled by (hue/2, saturation,
// lightness) into the RGBA16F temp target; pass 2 converts back to RGB.
// The grain scrolls with a hash of the effect's media time.
template<class Channel>
static void hslGrain(CDmElement *fx,DmeTime_t time,int width,int height,Channel *pixels,OverlayScale pixelScale){
    if(!hslGrainActive(fx))return;
    auto texture=grainTexture();
    if(!texture)return;
    const float scale[3]={fx->GetValue<float>("hue")*.5f,fx->GetValue<float>("saturation"),fx->GetValue<float>("lightness",.075f)};
    const float seconds=time.GetSeconds();
    const float biasU=.1f+std::fmod(seconds*10.f,.712f),biasV=.3f+std::fmod(seconds*3.f,.849f);
    if(!std::isfinite(biasU) || !std::isfinite(biasV))return;
    // filmgrain_vs20: grain uv = uv*(size/256)+bias with uv=(x+0.5)/size.
    // Retail size is GetPreviewSize (render size); x64 uses the output
    // size, which differs only for other-resolution exports (QT_PARITY.md).
    // A viewport scales its pixels to the render size.
    std::vector<OverlayTap> columns(width);
    for(int x=0;x<width;++x)
        columns[x]=overlayTap(((x+.5)/pixelScale.x/256.+biasU)*texture->w-.5,texture->w,false);
    const unsigned char *src=texture->rgba.data();
    for(int y=0;y<height;++y){
        const auto row=overlayTap(((y+.5)/pixelScale.y/256.+biasV)*texture->h-.5,texture->h,false);
        const unsigned char *row0=src+size_t(4)*row.first*texture->w,*row1=src+size_t(4)*row.second*texture->w;
        Channel *p=pixels+size_t(3)*y*width;
        for(int x=0;x<width;++x,p+=3){
            const auto &col=columns[x];
            float in[3],hsl[3],out[3];
            for(int k=0;k<3;++k)in[k]=unitClamp(loadChannel(p[channelSlot<Channel>(k)]));
            rgbToHsl(in,hsl);
            for(int k=0;k<3;++k){
                const int a=col.first*4+k,b=col.second*4+k;
                const float upper=row0[a]+col.fraction*(row0[b]-row0[a]);
                const float lower=row1[a]+col.fraction*(row1[b]-row1[a]);
                const float noise=(upper+row.fraction*(lower-upper))*(2.f/255.f)-1.f;
                hsl[k]+=noise*scale[k];
            }
            hslToRgb(hsl,out);
            for(int k=0;k<3;++k)p[channelSlot<Channel>(k)]=storeChannel<Channel>(unitClamp(out[k]));
        }
    }
}

// CDmeViewportFXClip: ScaleBiasX/Y about the center (scale 0 becomes
// 0.001), point-sampled from the clamped result, then copied back 1:1.
static float viewportBias(float in,float scale,float offset){
    if(scale==0.f)scale=.001f;
    return ((((in-.5f)*2.f)/scale)+offset)*.5f+.5f;
}
static bool viewportActive(CDmElement *fx){
    const float sx=fx->GetValue<float>("scalex",1.f),sy=fx->GetValue<float>("scaley",1.f);
    const float ox=fx->GetValue<float>("offsetx"),oy=fx->GetValue<float>("offsety");
    return std::isfinite(sx) && std::isfinite(sy) && std::isfinite(ox) && std::isfinite(oy) &&
           (sx!=1.f || sy!=1.f || ox!=0.f || oy!=0.f);
}
static int pointTexel(float coord,int size){
    const double texel=std::floor(double(coord)*size);
    if(!(texel>0))return 0;
    return texel>=size?size-1:int(texel);
}
template<class Channel>
static void viewportFx(CDmElement *fx,int width,int height,Channel *pixels,float *overlay,
                       const MovieFxLayer *layers,int layerCount){
    if(!viewportActive(fx))return;
    const float sx=fx->GetValue<float>("scalex",1.f),sy=fx->GetValue<float>("scaley",1.f);
    const float ox=fx->GetValue<float>("offsetx"),oy=fx->GetValue<float>("offsety");
    std::vector<int> columns(width),rows(height);
    for(int x=0;x<width;++x)columns[x]=pointTexel(viewportBias((x+.5f)/width,sx,ox),width);
    for(int y=0;y<height;++y)rows[y]=pointTexel(viewportBias((y+.5f)/height,sy,oy),height);
    auto remap=[&](auto *data,int channels){
        using T=std::remove_pointer_t<decltype(data)>;
        std::vector<T> source(data,data+size_t(width)*height*channels);
        for(int y=0;y<height;++y){
            const T *line=source.data()+size_t(channels)*rows[y]*width;
            T *dst=data+size_t(channels)*y*width;
            for(int x=0;x<width;++x)for(int c=0;c<channels;++c)dst[size_t(channels)*x+c]=line[size_t(channels)*columns[x]+c];
        }
    };
    remap(pixels,3);
    // The x64 overlay AOV follows the same geometry so it stays registered.
    if(overlay)remap(overlay,4);
    // Depth and the other float AOVs move with it too.
    for(int i=0;layers && i<layerCount;++i)
        if(layers[i].data && layers[i].channels>0)remap(layers[i].data,layers[i].channels);
}

// CDmeTextFXClip::ApplyEffect 0x244f60 draws the clip's "text" with
// DrawTextInRect 0x244b80 in the BoxRocket scheme font named by "font"
// (Resolve 0x244830, GetFont non-proportional). The runtime has no VGUI,
// so it reads the same scheme file retail loads (CMovieMaker 0x...1360,
// "Resource/BoxRocket.res") and builds each font the way vgui's Win32Font
// does: CreateFont with the scheme's tall/weight/italic/underline,
// NONANTIALIASED_QUALITY unless "antialias", SYMBOL_CHARSET for "symbol".
// The scheme's CustomFontFiles are registered privately the way
// CWin32Surface::AddCustomFontFile does (ValveFont::DecodeFont, then
// AddFontMemResourceEx). Of a font's numbered entries the one whose "yres"
// range holds the screen height wins, as in CScheme::LoadFonts (tall
// clipped to 127). Each glyph becomes a Win32Font glyph texture (white RGB,
// coverage alpha; luminance RGB without "antialias") one GetFontTall high,
// m_iHeight = tmHeight+dropshadow+2*outline, which is also the line step.
// fonteffects.cpp then runs in retail order on it: ApplyDropShadowToTexture
// ("dropshadow", offset 1), ApplyOutlineToTexture ("outline", size 1),
// ApplyGaussianBlurToTexture ("blur", alpha only, RGB forced white),
// ApplyScanlineEffectToTexture ("scanlines", RGB*0.7 off every Nth row)
// and ApplyRotaryEffectToTexture ("rotary"). The texture is modulated by
// the text colour and blended over, or added for "additive" (the
// $additive font page material: SRC_ALPHA, ONE). As in retail each glyph
// is its own cell (GetCharRGBA, effects per cell) and DrawPrintText lays
// the cells out left to right, later quads over earlier ones. "custom"
// only matters above U+00FF, which mbstowcs in the C locale never yields.
// A font name the scheme lacks draws nothing, as a zero HFont
// does in retail. Glyphs come from GDI, so edges can differ by a pixel from
// VGUI's glyph cache; text is placed in output pixels (retail: the
// render-size rect), so other-resolution exports differ like the grain.
struct TextFont{std::string name;std::wstring face;int tall=0,weight=0,blur=0,scanlines=0;bool antialias=false,underline=false,italic=false,strikeout=false,outline=false,shadow=false,symbol=false,rotary=false,additive=false;};
static std::vector<TextFont> textFonts;
static bool textFontsLoaded=false;
static std::vector<HANDLE> textFontFiles;
static bool yresMatches(const char *range,int height){
    int low=0,high=0;
    if(!range || sscanf(range,"%d %d",&low,&high)!=2)return false;
    return height>=low && height<=high;
}
static void loadTextFonts(){
    if(textFontsLoaded)return;
    textFontsLoaded=true;
    if(!g_pFullFileSystem)return;
    KeyValues *scheme=new KeyValues("Scheme");
    if(!scheme->LoadFromFile(g_pFullFileSystem,"resource/BoxRocket.res","PLATFORM") &&
       !scheme->LoadFromFile(g_pFullFileSystem,"resource/BoxRocket.res")){scheme->deleteThis();problem("cannot read the text effect scheme","resource/BoxRocket.res");return;}
    if(auto files=scheme->FindKey("CustomFontFiles")){
        for(auto entry=files->GetFirstSubKey();entry;entry=entry->GetNextKey()){
            const char *path=entry->GetFirstSubKey()?entry->GetString("font",nullptr):entry->GetString();
            if(!path || !*path)continue;
            CUtlBuffer bytes;
            if(!g_pFullFileSystem->ReadFile(path,"PLATFORM",bytes) && !g_pFullFileSystem->ReadFile(path,nullptr,bytes))continue;
            if(!ValveFont::DecodeFont(bytes))continue;
            DWORD count=0;
            if(HANDLE font=AddFontMemResourceEx(bytes.Base(),DWORD(bytes.TellPut()),nullptr,&count))textFontFiles.push_back(font);
        }
    }
    const int screenHeight=GetSystemMetrics(SM_CYSCREEN);
    if(auto fonts=scheme->FindKey("Fonts")){
        for(auto font=fonts->GetFirstSubKey();font;font=font->GetNextKey()){
            KeyValues *chosen=nullptr;
            for(auto entry=font->GetFirstSubKey();entry;entry=entry->GetNextKey()){
                if(!entry->GetFirstSubKey())continue;
                if(!chosen)chosen=entry;
                if(yresMatches(entry->GetString("yres",nullptr),screenHeight)){chosen=entry;break;}
            }
            if(!chosen)continue;
            TextFont f;
            f.name=font->GetName();
            const char *face=chosen->GetString("name","");
            for(const char *c=face;*c;++c)f.face.push_back(wchar_t(static_cast<unsigned char>(*c)));
            f.tall=MIN(chosen->GetInt("tall"),127);
            f.weight=chosen->GetInt("weight");
            f.antialias=chosen->GetInt("antialias")!=0;
            f.underline=chosen->GetInt("underline")!=0;
            f.italic=chosen->GetInt("italic")!=0;
            f.strikeout=chosen->GetInt("strikeout")!=0;
            f.outline=chosen->GetInt("outline")!=0;
            f.shadow=chosen->GetInt("dropshadow")!=0;
            f.symbol=chosen->GetInt("symbol")!=0;
            f.rotary=chosen->GetInt("rotary")!=0;
            f.additive=chosen->GetInt("additive")!=0;
            // Retail stackallocs (2*blur+1) weights; a negative value is
            // treated as none.
            f.blur=MAX(chosen->GetInt("blur"),0);
            f.scanlines=chosen->GetInt("scanlines");
            textFonts.push_back(std::move(f));
        }
    }
    scheme->deleteThis();
}
// One memory DC with a top-down 32-bit DIB, grown as needed and reused
// across frames, plus one HFONT per scheme font. Released with the other
// overlay caches.
// One cached glyph: CWin32Font's widened ABC widths and, once drawn,
// its GetCharRGBA cell (wide x tall RGBA), as CFontTextureCache keeps it.
struct TextGlyph{int a=0,b=0,c=0;bool rendered=false;int wide=0,tall=0;std::vector<unsigned char> rgba;};
struct TextCanvas{
    HDC dc=nullptr;
    HBITMAP bitmap=nullptr;
    HGDIOBJ oldBitmap=nullptr,oldFont=nullptr;
    unsigned *bits=nullptr;
    int w=0,h=0;
    std::vector<HFONT> fonts;
    std::vector<bool> tried;
    std::vector<std::map<wchar_t,TextGlyph>> glyphs;
    void release(){
        if(dc){
            if(oldFont)SelectObject(dc,oldFont);
            if(oldBitmap)SelectObject(dc,oldBitmap);
            DeleteDC(dc);
        }
        if(bitmap)DeleteObject(bitmap);
        for(auto font:fonts)if(font)DeleteObject(font);
        *this=TextCanvas{};
    }
    bool ensure(int width,int height){
        if(!dc){
            dc=CreateCompatibleDC(nullptr);
            if(!dc)return false;
            SetBkMode(dc,TRANSPARENT);
            SetTextColor(dc,RGB(255,255,255));
            SetTextAlign(dc,TA_LEFT|TA_TOP|TA_NOUPDATECP);
        }
        if(bitmap && width<=w && height<=h)return true;
        const int nw=width>w?width:w,nh=height>h?height:h;
        BITMAPINFO info={};
        info.bmiHeader.biSize=sizeof(info.bmiHeader);
        info.bmiHeader.biWidth=nw;
        info.bmiHeader.biHeight=-nh;
        info.bmiHeader.biPlanes=1;
        info.bmiHeader.biBitCount=32;
        info.bmiHeader.biCompression=BI_RGB;
        void *memory=nullptr;
        HBITMAP fresh=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&memory,nullptr,0);
        if(!fresh || !memory){if(fresh)DeleteObject(fresh);return false;}
        HGDIOBJ previous=SelectObject(dc,fresh);
        if(!oldBitmap)oldBitmap=previous;
        if(bitmap)DeleteObject(bitmap);
        bitmap=fresh;bits=static_cast<unsigned*>(memory);w=nw;h=nh;
        return true;
    }
    HFONT font(int index){
        if(fonts.size()<textFonts.size()){fonts.resize(textFonts.size(),nullptr);tried.resize(textFonts.size(),false);}
        if(!tried[index]){
            tried[index]=true;
            const auto &f=textFonts[index];
            fonts[index]=CreateFontW(f.tall,0,0,0,f.weight,f.italic,f.underline,f.strikeout,f.symbol?SYMBOL_CHARSET:ANSI_CHARSET,OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS,f.antialias?ANTIALIASED_QUALITY:NONANTIALIASED_QUALITY,DEFAULT_PITCH|FF_DONTCARE,f.face.c_str());
        }
        return fonts[index];
    }
};
static TextCanvas textCanvas;
static int textFontIndex(CDmElement *fx){
    const char *name=fx->GetValueString("font");
    if(!name)return -1;
    loadTextFonts();
    for(int i=0;i<int(textFonts.size());++i)if(!_stricmp(name,textFonts[i].name.c_str()))return i;
    return -1;
}
static bool textActive(CDmElement *fx){
    const char *text=fx->GetValueString("text");
    return text && *text && fx->GetValue<Color>("textColor",Color(255,255,255,255)).a()>0 && textFontIndex(fx)>=0;
}
// CWin32Font::GetCharABCWidths: GDI's ABC widths of one character, widened
// by the effect padding (A and C lose blur+outline, C also the shadow, B
// gains both sides plus the shadow). These are the cached values every
// later lookup returns; retail's very first lookup of a character in a
// session returns the raw widths, a one-off not reproduced here.
static TextGlyph &textGlyph(int fontIndex,wchar_t ch,const TEXTMETRICW &metrics){
    if(textCanvas.glyphs.size()<textFonts.size())textCanvas.glyphs.resize(textFonts.size());
    auto &cache=textCanvas.glyphs[fontIndex];
    auto found=cache.find(ch);
    if(found!=cache.end())return found->second;
    const auto &style=textFonts[fontIndex];
    const int shadow=style.shadow?1:0,outline=style.outline?1:0;
    int a=0,b=0,c=0;
    ABC abc={};
    if(GetCharABCWidthsW(textCanvas.dc,ch,ch,&abc) || GetCharABCWidthsA(textCanvas.dc,ch,ch,&abc)){a=abc.abcA;b=int(abc.abcB);c=abc.abcC;}
    else{
        char mbcs[6]={};
        WideCharToMultiByte(CP_ACP,0,&ch,1,mbcs,sizeof(mbcs),nullptr,nullptr);
        SIZE size={};
        if(GetTextExtentPoint32A(textCanvas.dc,mbcs,int(strlen(mbcs)),&size))b=size.cx;
        else b=metrics.tmMaxCharWidth;
    }
    TextGlyph glyph;
    glyph.a=a-style.blur-outline;
    glyph.b=b+(style.blur+outline)*2+shadow;
    glyph.c=c-style.blur-shadow-outline;
    return cache.emplace(ch,std::move(glyph)).first->second;
}
// fonteffects.cpp, literally, on one glyph cell.
static void textDropShadow(int rgbaWide,int rgbaTall,unsigned char *rgba,int offset){
    if(!offset)return;
    for(int y=rgbaTall-1;y>=offset;--y)for(int x=rgbaWide-1;x>=offset;--x){
        unsigned char *dest=&rgba[(x+y*rgbaWide)*4];
        if(dest[3])continue;
        const unsigned char *src=&rgba[(x-offset+(y-offset)*rgbaWide)*4];
        dest[0]=dest[1]=dest[2]=0;
        dest[3]=src[3];
    }
}
static void textOutline(int rgbaWide,int rgbaTall,unsigned char *rgba,int size){
    if(!size)return;
    for(int y=0;y<rgbaTall;++y)for(int x=0;x<rgbaWide;++x){
        unsigned char *src=&rgba[(x+y*rgbaWide)*4];
        if(src[3])continue;
        for(int sx=-size;sx<=size;++sx)for(int sy=-size;sy<=size;++sy){
            if(!sx && !sy)continue;
            const int tx=sx+x,ty=sy+y;
            if(tx<0 || tx>=rgbaWide || ty<0 || ty>=rgbaTall)continue;
            const unsigned char *test=&rgba[(tx+ty*rgbaWide)*4];
            if(test[0] && test[1] && test[2] && test[3]){src[0]=src[1]=src[2]=0;src[3]=255;}
        }
    }
}
static void textBlur(int rgbaWide,int rgbaTall,unsigned char *rgba,int blur){
    if(!blur)return;
    std::vector<float> gauss(size_t(blur)*2+1);
    const double sigma=0.683*blur;
    for(int x=0;x<=blur*2;++x){
        const int val=x-blur;
        gauss[x]=static_cast<float>((float)(1.0f/sqrt(2*3.14*sigma*sigma))*pow(2.7,-1*(val*val)/(2*sigma*sigma)));
    }
    const std::vector<unsigned char> src(rgba,rgba+size_t(rgbaWide)*rgbaTall*4);
    unsigned char *dest=rgba;
    for(int y=0;y<rgbaTall;++y)for(int x=0;x<rgbaWide;++x,dest+=4){
        // GetBlurValueForPixel: alpha from the first channel, RGB white.
        float accum=0.f;
        const int maxX=MIN(x+blur,rgbaWide-1),minX=MAX(x-blur,0);
        const int maxY=MIN(y+blur,rgbaTall-1),minY=MAX(y-blur,0);
        for(int sx=minX;sx<=maxX;++sx)for(int sy=minY;sy<=maxY;++sy)
            accum+=(src[(size_t(sx)+size_t(sy)*rgbaWide)*4]*(gauss[sx-x+blur]*gauss[sy-y+blur]));
        dest[0]=dest[1]=dest[2]=255;
        dest[3]=static_cast<unsigned char>(MIN((int)accum,255));
    }
}
static void textScanlines(int rgbaWide,int rgbaTall,unsigned char *rgba,int scanlines){
    if(scanlines<2)return;
    const float scale=0.7f;
    for(int y=0;y<rgbaTall;++y){
        if(y%scanlines==0)continue;
        unsigned char *bits=&rgba[(y*rgbaWide)*4];
        for(int x=0;x<rgbaWide;++x,bits+=4)for(int k=0;k<3;++k)bits[k]=static_cast<unsigned char>(bits[k]*scale);
    }
}
static void textRotary(int rgbaWide,int rgbaTall,unsigned char *rgba,bool rotary){
    if(!rotary)return;
    const int y=int(rgbaTall*0.5);
    unsigned char *line=&rgba[(y*rgbaWide)*4];
    for(int x=0;x<rgbaWide;++x,line+=4){line[0]=line[1]=line[2]=127;line[3]=255;}
}
// CWin32Font::GetCharRGBA into the zeroed cell CFontTextureCache hands it
// (MAX(B,1) wide, plus A+C when underlined; GetFontTall high). Antialiased
// fonts take GetGlyphOutline's GGO_GRAY8 box (white, alpha gray/64), its
// left edge at blur+outline and its top at ascent minus the glyph origin,
// so underline and strikeout are not drawn. Otherwise the character is
// drawn with ExtTextOut at -A into a tmMaxCharWidth+2*outline by
// GetFontTall bitmap and copied without the outline border rows and
// columns (and the shadow column), alpha the luminance; the shadow row at
// the bottom is cleared. Then the effects run on the cell in retail order.
static void textGlyphCell(int fontIndex,wchar_t ch,TextGlyph &glyph,const TEXTMETRICW &metrics){
    glyph.rendered=true;
    const auto &style=textFonts[fontIndex];
    const int shadow=style.shadow?1:0,outline=style.outline?1:0,blur=style.blur;
    const int height=int(metrics.tmHeight)+shadow+2*outline;
    const int rgbaWide=MAX(glyph.b,1)+(style.underline?glyph.a+glyph.c:0),rgbaTall=MAX(height,1);
    if(rgbaWide<=0)return;
    glyph.wide=rgbaWide;glyph.tall=rgbaTall;
    glyph.rgba.assign(size_t(rgbaWide)*rgbaTall*4,0);
    unsigned char *rgba=glyph.rgba.data();
    int wide=glyph.b;
    if(style.underline)wide+=glyph.a+glyph.c;
    int tall=height;
    // "custom" is never set for the C-locale range, so above U+00FF the
    // glyph is not antialiased.
    const bool antialias=style.antialias && ch<=0x00FF;
    static std::vector<unsigned char> outlineBits;
    GLYPHMETRICS gm={};
    const MAT2 mat2={{0,1},{0,0},{0,0},{0,1}};
    int bytes=0;
    if(antialias){
        const DWORD needed=GetGlyphOutlineW(textCanvas.dc,ch,GGO_GRAY8_BITMAP,&gm,0,nullptr,&mat2);
        if(needed!=GDI_ERROR && needed>0){
            outlineBits.assign(needed,0);
            if(GetGlyphOutlineW(textCanvas.dc,ch,GGO_GRAY8_BITMAP,&gm,needed,outlineBits.data(),&mat2)!=GDI_ERROR)bytes=int(needed);
        }
    }
    if(bytes>0){
        // Rows are DWORD aligned.
        int pitch=int(gm.gmBlackBoxX);
        while(pitch%4)++pitch;
        const int pushDown=int(metrics.tmAscent)-gm.gmptGlyphOrigin.y;
        int xstart=0;
        if(int(gm.gmBlackBoxX)>=glyph.b+2)xstart=(int(gm.gmBlackBoxX)-glyph.b)/2;
        for(int j=0;j<int(gm.gmBlackBoxY);++j)for(int i=xstart;i<int(gm.gmBlackBoxX);++i){
            const int x=i-xstart+blur+outline,y=j+pushDown;
            // Retail has no lower bound on y; rows above the cell are dropped.
            if(x>=rgbaWide || y>=rgbaTall || y<0 || size_t(j)*pitch+i>=outlineBits.size())continue;
            const unsigned char gray=outlineBits[size_t(j)*pitch+i];
            float r=0.f,a=0.f;
            if(gray){r=1.f;a=(gray+0)/64.0f;if(a>1.f)a=1.f;}
            if(ch=='\t')r=0.f;
            unsigned char *dst=&rgba[(size_t(y)*rgbaWide+x)*4];
            dst[0]=dst[1]=dst[2]=static_cast<unsigned char>(r*255.0f);
            dst[3]=static_cast<unsigned char>(a*255.0f);
        }
    }else{
        const int bitmapW=int(metrics.tmMaxCharWidth)+outline*2,bitmapH=height;
        if(bitmapW<=0 || bitmapH<=0)return;
        // A failed DIB (GDI pressure) is not cached: a later frame retries.
        if(!textCanvas.ensure(bitmapW,bitmapH)){glyph.rendered=false;return;}
        GdiFlush();
        // The ETO_OPAQUE clear and the opaque black background.
        for(int row=0;row<bitmapH;++row)memset(textCanvas.bits+size_t(row)*textCanvas.w,0,size_t(bitmapW)*4);
        ExtTextOutW(textCanvas.dc,style.underline?0:-glyph.a,0,0,nullptr,&ch,1,nullptr);
        GdiFlush();
        if(wide>bitmapW)wide=bitmapW;
        if(tall>bitmapH)tall=bitmapH;
        for(int j=outline;j<tall-outline;++j)for(int i=outline;i<wide-shadow-outline;++i){
            if(i>=rgbaWide || j>=rgbaTall)continue;
            const unsigned char *src=reinterpret_cast<const unsigned char*>(textCanvas.bits+size_t(j)*textCanvas.w+i);
            unsigned char r=src[0],g=src[1],b=src[2];
            if(ch=='\t')r=g=b=0;
            unsigned char *dst=&rgba[(size_t(j)*rgbaWide+i)*4];
            dst[0]=r;dst[1]=g;dst[2]=b;
            dst[3]=static_cast<unsigned char>((float)r*0.34f+(float)g*0.55f+(float)b*0.11f);
        }
        if(shadow && height>0){
            unsigned char *dst=&rgba[size_t(height-1)*rgbaWide*4];
            for(int i=0;i<wide && i<rgbaWide;++i,dst+=4)dst[0]=dst[1]=dst[2]=dst[3]=0;
        }
    }
    textDropShadow(rgbaWide,rgbaTall,rgba,shadow);
    textOutline(rgbaWide,rgbaTall,rgba,outline);
    textBlur(rgbaWide,rgbaTall,rgba,blur);
    textScanlines(rgbaWide,rgbaTall,rgba,style.scanlines);
    textRotary(rgbaWide,rgbaTall,rgba,style.rotary);
}
template<class Channel>
static void textFx(CDmElement *fx,DmeTime_t time,double fps,int width,int height,Channel *pixels,float *overlay){
    if(!textActive(fx))return;
    const int fontIndex=textFontIndex(fx);
    if(!textCanvas.ensure(1,1))return;
    HFONT font=textCanvas.font(fontIndex);
    if(!font)return;
    HGDIOBJ previous=SelectObject(textCanvas.dc,font);
    if(!textCanvas.oldFont)textCanvas.oldFont=previous;
    TEXTMETRICW metrics={};
    if(!GetTextMetricsW(textCanvas.dc,&metrics))return;
    const auto &style=textFonts[fontIndex];
    const int shadowOffset=style.shadow?1:0,outlineSize=style.outline?1:0;
    // GetFontTall is Win32Font's m_iHeight: the cell grows by the shadow
    // offset and twice the outline, and DrawTextInRect steps lines by it.
    const int64_t tall=int64_t(metrics.tmHeight)+shadowOffset+2*outlineSize;
    // The document frame rate; retail falls back to 24 without a document.
    const int frameIndex=time.CurrentFrame(DmeFramerate_t(float(fps>0?fps:24.)));
    const int64_t xOffset=int64_t(fx->GetValue<int>("xOffset"))+int64_t(fx->GetValue<int>("xSpeed"))*frameIndex;
    const int64_t yOffset=int64_t(fx->GetValue<int>("yOffset"))+int64_t(fx->GetValue<int>("ySpeed"))*frameIndex;
    const int hAlign=fx->GetValue<int>("horizontalAlignment"),vAlign=fx->GetValue<int>("verticalAlignment");
    const Color color=fx->GetValue<Color>("textColor",Color(255,255,255,255));
    const char *text=fx->GetValueString("text");
    const float rgb[3]={color.r()/255.f,color.g()/255.f,color.b()/255.f};
    const float opacity=color.a()/255.f;
    // The $additive font page blends SRC_ALPHA, ONE: colour is added. In
    // the premultiplied overlay AOV that adds RGB and leaves coverage.
    const bool additive=style.additive;
    auto blend=[&](Channel *dst,float *layer,const float *tint,float alpha){
        if(additive){
            if(layer)for(int k=0;k<3;++k)layer[k]=MIN(layer[k]+alpha*tint[k],1.f);
            for(int k=0;k<3;++k){
                Channel &value=dst[channelSlot<Channel>(k)];
                if constexpr(std::is_same<Channel,float>::value){
                    // Saturate like the 8-bit target, but leave HDR input alone.
                    const float sum=value+alpha*tint[k];
                    value=value<=1.f?MIN(sum,1.f):sum;
                }else{
                    value=static_cast<unsigned char>(MIN(value+alpha*tint[k]*255.f+.5f,255.f));
                }
            }
            return;
        }
        if(layer){
            for(int k=0;k<3;++k)layer[k]=(1-alpha)*layer[k]+alpha*tint[k];
            layer[3]=alpha+(1-alpha)*layer[3];
        }
        for(int k=0;k<3;++k){
            Channel &value=dst[channelSlot<Channel>(k)];
            if constexpr(std::is_same<Channel,float>::value){
                if(alpha==1.f)value=tint[k];
                else value=(1.f-alpha)*value+alpha*tint[k];
            }else{
                const float target=tint[k]*255.f;
                value=static_cast<unsigned char>(value+alpha*(target-value)+.5f);
            }
        }
    };
    // Lines split at '\n'; a trailing newline adds no line.
    int64_t lineCount=1;
    for(const char *p=text;*p;++p)if(*p=='\n' && p[1])++lineCount;
    int64_t y=vAlign<0?0:vAlign>0?height-tall*lineCount-1:(height-tall*lineCount-1)/2;
    y+=yOffset;
    const char *cursor=text;
    std::wstring line;
    for(int64_t i=0;i<lineCount && cursor;++i,y+=tall){
        const char *newline=strchr(cursor,'\n');
        const size_t length=newline?size_t(newline-cursor):strlen(cursor);
        line.clear();
        // mbstowcs_s in the C locale into a 1024-character buffer.
        for(size_t k=0;k<length && k<1023;++k)line.push_back(wchar_t(static_cast<unsigned char>(cursor[k])));
        cursor=newline?newline+1:nullptr;
        if(line.empty())continue;
        // CMatSystemSurface::DrawTextLen: B+C of each character, A ignored.
        // It reads the bytes as signed char, so 0x80-0xFF reach
        // GetCharABCwide negative, no amalgam range (all start at 0) holds
        // them, and the width is the amalgam's raw max char width, C zero.
        int64_t wide=0;
        // (The extended fallback font of a non-foreign-capable amalgam is not
        // modelled, so this is the face's own tmMaxCharWidth.)
        for(wchar_t ch:line){
            if(ch>=0x80){wide+=metrics.tmMaxCharWidth;continue;}
            const TextGlyph &g=textGlyph(fontIndex,ch,metrics);
            wide+=g.b+g.c;
        }
        int64_t x=hAlign<0?0:hAlign>0?width-wide-1:(width-wide-1)/2;
        x+=xOffset;
        if(y+tall<=0 || y>=height)continue;
        // CMatSystemSurface::DrawPrintText: one quad per non-space glyph at
        // pen+A, B wide (plus A+C underlined, which also walks the pen back
        // by A each glyph), GetFontTall high; the pen advances A+B+C. Quads
        // are drawn in order, so a later glyph's texels blend (or add) over
        // the earlier ones where cells overlap. $vertexcolor modulates the
        // texel: RGB by the text colour, alpha by its alpha. Only texels
        // inside the frame are written.
        int64_t penX=x,total=0;
        for(wchar_t ch:line){
            TextGlyph &g=textGlyph(fontIndex,ch,metrics);
            int textureWide=g.b;
            if(style.underline){textureWide+=g.a+g.c;penX-=g.a;}
            if(!iswspace(ch) || style.underline){
                if(!g.rendered)textGlyphCell(fontIndex,ch,g,metrics);
                const int64_t ulx=penX+total+g.a;
                const int quadW=MIN(textureWide,g.wide),quadH=int(MIN(tall,int64_t(g.tall)));
                if(!g.rgba.empty() && quadW>0 && ulx+quadW>0 && ulx<width){
                    for(int row=0;row<quadH;++row){
                        const int64_t frameY=y+row;
                        if(frameY<0 || frameY>=height)continue;
                        for(int col=0;col<quadW;++col){
                            const int64_t frameX=ulx+col;
                            if(frameX<0 || frameX>=width)continue;
                            const unsigned char *p=&g.rgba[(size_t(row)*g.wide+col)*4];
                            if(!p[3])continue;
                            const float tint[3]={rgb[0]*(p[0]/255.f),rgb[1]*(p[1]/255.f),rgb[2]*(p[2]/255.f)};
                            const size_t index=size_t(frameY)*width+size_t(frameX);
                            blend(pixels+3*index,overlay?overlay+4*index:nullptr,tint,opacity*(p[3]/255.f));
                        }
                    }
                }
            }
            total+=int64_t(g.a)+g.b+g.c;
        }
    }
}
// Text for a viewport of another size. GDI glyphs are hinted, so a font at
// another height would lay the text out differently. Draw it once at the
// render size and resample the premultiplied layer onto the frame.
static void scaledTextFx(CDmElement *fx,DmeTime_t time,double fps,int width,int height,unsigned char *pixels,OverlayScale scale){
    if(!textActive(fx))return;
    const int w=MAX(1,int(width/scale.x+.5)),h=MAX(1,int(height/scale.y+.5));
    std::vector<unsigned char> under(size_t(w)*h*3);
    std::vector<float> layer(size_t(w)*h*4);
    textFx(fx,time,fps,w,h,under.data(),layer.data());
    int left=w,top=h,right=-1,bottom=-1;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        const float *p=&layer[(size_t(y)*w+x)*4];
        if(!p[0] && !p[1] && !p[2] && !p[3])continue;
        left=MIN(left,x);right=MAX(right,x);top=MIN(top,y);bottom=y;
    }
    if(right<left)return;
    const double stepX=double(w)/width,stepY=double(h)/height;
    // Average several taps when shrinking so thin strokes do not drop out.
    const int tapsX=MAX(1,int(std::ceil(stepX))),tapsY=MAX(1,int(std::ceil(stepY)));
    const int x0=MAX(0,int((left-1)/stepX)-1),x1=MIN(width-1,int((right+2)/stepX)+1);
    const int y0=MAX(0,int((top-1)/stepY)-1),y1=MIN(height-1,int((bottom+2)/stepY)+1);
    for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
        float sum[4]={};
        for(int j=0;j<tapsY;++j)for(int i=0;i<tapsX;++i){
            const auto col=overlayTap((x+(i+.5)/tapsX)*stepX-.5,w,true);
            const auto row=overlayTap((y+(j+.5)/tapsY)*stepY-.5,h,true);
            const float *a=&layer[size_t(row.first)*w*4],*b=&layer[size_t(row.second)*w*4];
            for(int k=0;k<4;++k){
                const float upper=a[col.first*4+k]+col.fraction*(a[col.second*4+k]-a[col.first*4+k]);
                const float lower=b[col.first*4+k]+col.fraction*(b[col.second*4+k]-b[col.first*4+k]);
                sum[k]+=upper+row.fraction*(lower-upper);
            }
        }
        const float weight=1.f/(tapsX*tapsY);
        unsigned char *p=pixels+(size_t(y)*width+x)*3;
        for(int k=0;k<3;++k){
            unsigned char &value=p[channelSlot<unsigned char>(k)];
            value=static_cast<unsigned char>(MIN(value*(1.f-sum[3]*weight)+sum[k]*weight*255.f+.5f,255.f));
        }
    }
}
#include "overlays_enginepost.inl"
template<class Channel>
bool draw(CDmElement *effect,DmeTime_t media,float materialTime,float materialDelta,int width,int height,Channel *pixels,float *overlay,OverlayScale scale) {
    if(!effect || effect->GetValue<bool>("mute")) return true;
    const char* name=effect->GetValueString("material");
    if(!name || !*name) return true;
    Color color=effect->GetValue<Color>("overlaycolor",Color(255,255,255,255));
    if(!color.a()) return true;
    const bool full=effect->GetValue<bool>("fullscreen",true);
    int left=full?0:effect->GetValue<int>("left"),top=full?0:effect->GetValue<int>("top");
    int dw=full?width:effect->GetValue<int>("width",1),dh=full?height:effect->GetValue<int>("height",1);
    if(!full && !scale.none() && dw>0 && dh>0){
        // Round the edges, not the size, so adjoining overlays still meet.
        auto place=[](int64_t v,double by){return int(clamp(std::floor(v*by+.5),-1e9,1e9));};
        const int right=place(int64_t(left)+dw,scale.x),bottom=place(int64_t(top)+dh,scale.y);
        left=place(left,scale.x);top=place(top,scale.y);
        dw=MAX(1,right-left);dh=MAX(1,bottom-top);
    }
    if(dw<=0 || dh<=0 || left>=width || top>=height)return true;
    const int xBegin=left<0?0:left,yBegin=top<0?0:top;
    const int xEnd=(int64_t(left)+dw>width)?width:left+dw;
    const int yEnd=(int64_t(top)+dh>height)?height:top+dh;
    if(xBegin>=xEnd || yBegin>=yEnd)return true;
    auto path=materialPath(name,".vmt");
    if(path.empty())return problem("invalid overlay material",name);
    auto image=cachedSurface(path);
    if(!image) return false;
    if(!image->select(image->frameAt(materialTime,materialDelta)))return problem("overlay frame decode failed",name);
    const auto src=image->rgba.data();
    const int w=image->w,h=image->h;
    if(full && w==1 && h==1 && !src[0] && !src[1] && !src[2] && !image->translucent && color.a()==255) {
        memset(pixels,0,size_t(width)*height*3*sizeof(Channel));
        if(overlay){
            memset(overlay,0,size_t(width)*height*4*sizeof(float));
            for(size_t i=0;i<size_t(width)*height;++i)overlay[4*i+3]=1;
        }
        return true;
    }
    const bool crop=effect->GetValue<bool>("useSubRect");
    double u=crop?effect->GetValue<int>("subRectLeft"):0,v=crop?effect->GetValue<int>("subRectTop"):0;
    const int sw=crop?effect->GetValue<int>("subRectWidth"):w,sh=crop?effect->GetValue<int>("subRectHeight"):h;
    const float speed=effect->GetValue<float>("movementSpeed");
    if(speed!=0){
        auto clip=CastElement<CDmeClip>(effect);
        const double t=clip?clip->ToChildMediaTime(media,false).GetSeconds():media.GetSeconds();
        const double angle=effect->GetValue<float>("movementAngle")*(3.141592653589793/180.);
        if(!std::isfinite(angle) || !std::isfinite(speed))return problem("invalid overlay motion",name);
        u-=t*speed*std::cos(angle);v+=t*speed*std::sin(angle);
    }
    std::vector<OverlayTap> columns(xEnd-xBegin);
    for(int x=xBegin;x<xEnd;++x)
        columns[x-xBegin]=overlayTap(u+(x+.5f-left)*(sw-1.f)/dw,w,image->clampS);
    const float tint[3]={color.b()/255.f,color.g()/255.f,color.r()/255.f};
    for(int y=yBegin;y<yEnd;y++) {
        const auto row=overlayTap(v+(y+.5f-top)*(sh-1.f)/dh,h,image->clampT);
        auto row0=src+size_t(4)*row.first*w,row1=src+size_t(4)*row.second*w;
        const float dy=row.fraction;
        auto dst=pixels+3*(size_t(y)*width+xBegin);
        for(int x=xBegin;x<xEnd;x++,dst+=3) {
            const auto &col=columns[x-xBegin];
            const int x0=col.first,x1=col.second;
            const float dx=col.fraction;
            auto sample=[&](int k) {
                int a=x0*4+k,b=x1*4+k;
                float upper=row0[a]+dx*(row0[b]-row0[a]);
                float lower=row1[a]+dx*(row1[b]-row1[a]);
                return upper+dy*(lower-upper);
            };
            float alpha=color.a()/255.f;
            if(image->translucent) alpha*=sample(3)/255.f;
            auto layer=overlay?overlay+4*(size_t(y)*width+x):nullptr;
            if(layer)layer[3]=alpha+(1-alpha)*layer[3];
            for(int k=0;k<3;k++) {
                float target=sample(2-k)*tint[k];
                if constexpr(std::is_same<Channel,float>::value) {
                    // sfm_integercombine_ps2x.fxc applies SrgbLinearToGamma
                    // even for a float layoff. Match the overlay's display
                    // values without quantizing or clamping the camera RGB.
                    if(layer)layer[2-k]=(1-alpha)*layer[2-k]+alpha*(target/255.f);
                    float &value=dst[2-k];
                    if(alpha==1.f) value=target/255.f;
                    else if(alpha>0.f) value=(1.f-alpha)*value+alpha*(target/255.f);
                } else {
                    dst[k]=static_cast<unsigned char>(dst[k]+alpha*(target-dst[k])+.5f);
                }
            }
        }
    }
    return true;
}

template<class Channel>
bool compositeOverlayStack(const SfmMovieFrame& frame,int width,int height,Channel* pixels,float *overlay=nullptr,
                           const MovieFxLayer *layers=nullptr,int layerCount=0,const MovieOverlayReference *reference=nullptr) {
    if(!pixels || width<=0 || height<=0 || width>32000 || height>18000 || !frame.film) return false;
    if(!frame.camera) memset(pixels,0,size_t(width)*height*3*sizeof(Channel));
    if(overlay)memset(overlay,0,size_t(width)*height*4*sizeof(float));
    const int renderHeight=reference?reference->height:height;
    OverlayScale scale;
    if(reference){scale.x=double(width)/reference->width;scale.y=double(height)/reference->height;}
    // CMovieDoc::RenderEffects orders child then parent film overlays, followed
    // by child then parent FX tracks, each traversed back-to-front.
    CDmeFilmClip* clips[]={frame.shot,frame.film};
    // Drive the client proxy clock from movie time for reproducible seeks
    // and identical animation phases in all tiles and both eyes.
    const float materialTime=DmeTime_t(frame.globalTicks).GetSeconds();
    const float materialDelta=frame.fps>0?float(1./frame.fps):0.f;
    const auto movieTime=frame.film->GetStartTime()+DmeTime_t(frame.globalTicks);
    const auto movieMedia=frame.film->ToChildMediaTime(movieTime);
    auto media=[&](CDmeFilmClip *clip){return clip==frame.shot?DmeTime_t(frame.shotTicks):movieMedia;};
    for(auto clip:clips)if(clip){
        if(!draw(clip->GetValueElement<CDmElement>("materialOverlay"),media(clip),materialTime,materialDelta,width,height,pixels,overlay,scale))return false;
        // DrawOverlay applies the film fade after its own overlay, before
        // the parent's overlay and before either film's effects tracks.
        const auto time=clip==frame.shot?movieMedia:movieTime;
        const int in=clip->GetValue<DmeTime_t>("fadeIn").GetTenthsOfMS();
        const int out=clip->GetValue<DmeTime_t>("fadeOut").GetTenthsOfMS();
        float gain=1.f;
        if(in>0)gain=MIN(gain,float((time-clip->GetStartTime()).GetTenthsOfMS())/in);
        if(out>0)gain=MIN(gain,float((clip->GetEndTime()-time).GetTenthsOfMS())/out);
        if(gain<1.f){
            // A fade is a black over operation in SFM display space.
            if(overlay){
                gain=MAX(0.f,gain);
                for(size_t i=0;i<size_t(width)*height;++i){
                    float *p=overlay+4*i;
                    p[0]*=gain;p[1]*=gain;p[2]*=gain;p[3]=1-gain*(1-p[3]);
                }
            }
            if(gain<=0)memset(pixels,0,size_t(width)*height*3*sizeof(Channel));
            else for(size_t i=0;i<size_t(width)*height*3;i++){
                if constexpr(std::is_same<Channel,float>::value)pixels[i]*=gain;
                else pixels[i]=static_cast<Channel>(pixels[i]*gain+.5f);
            }
        }
    }
    for(auto clip:clips) {
        if(!clip) continue;
        auto time=media(clip);
        CUtlVector<CDmeClip*> list;
        clip->FindClipsAtTime(DMECLIP_FX,time,DMESKIP_MUTED,list);
        for(int i=list.Count()-1;i>=0;--i) {
            auto fx=list[i];
            if(!fx)continue;
            const char *type=fx->GetTypeString();
            if(!strcmp(type,"DmeMaterialOverlayFXClip")){
                if(!draw(fx,time,materialTime,materialDelta,width,height,pixels,overlay,scale)) return false;
            }
            // Retail FX clips carry no fade: each effect applies at full
            // strength (color correction scales by its own weight). The
            // color effects leave the x64 overlay AOV untouched.
            else if(!strcmp(type,"DmeColorCorrectionFXClip"))colorCorrect(fx,width,height,pixels);
            else if(!strcmp(type,"DmeHSLGrainFXClip"))hslGrain(fx,time,width,height,pixels,scale);
            else if(!strcmp(type,"DmeViewportFXClip"))viewportFx(fx,width,height,pixels,overlay,layers,layerCount);
            // Text is drawn over the result like a material overlay, so it
            // also lands in the overlay AOV.
            else if(!strcmp(type,"DmeTextFXClip")){
                if constexpr(std::is_same<Channel,unsigned char>::value){
                    if(!scale.none()){scaledTextFx(fx,time,frame.fps,width,height,pixels,scale);continue;}
                }
                textFx(fx,time,frame.fps,width,height,pixels,overlay);
            }
            // Engine_Post_dx9 tool pass (overlays_enginepost.inl).
            else if(!strcmp(type,"DmeEnginePostFXClip"))enginePost(fx,time,width,height,pixels,renderHeight);
        }
    }
    return true;
}
}

void ResetOverlaySurfaces(){
    for(auto &entry:cache)entry=Surface{};
    previewSurface=Surface{};
    lookups.clear();
    grain=GrainTexture{};
    textCanvas.release();
    postNoise=PostTexture{};
    postVignette=PostTexture{};
}

// DmeEnginePostFXClip counts when any Engine_Post_dx9 term changes the
// image (noise at an unknown size counts; the render gates it by height).
bool MovieFxClipRendered(CDmeClip *fx){
    if(!fx)return false;
    const char *type=fx->GetTypeString();
    if(!strcmp(type,"DmeMaterialOverlayFXClip"))return true;
    if(!strcmp(type,"DmeColorCorrectionFXClip"))return colorCorrectionActive(fx);
    if(!strcmp(type,"DmeHSLGrainFXClip"))return hslGrainActive(fx);
    if(!strcmp(type,"DmeViewportFXClip"))return viewportActive(fx);
    if(!strcmp(type,"DmeTextFXClip"))return textActive(fx);
    if(!strcmp(type,"DmeEnginePostFXClip"))return enginePostActive(fx);
    return false;
}

bool RenderMovieOverlay(const SfmMovieFrame& frame,int width,int height,unsigned char* bgr,
                        const MovieFxLayer* layers,int layerCount,const MovieOverlayReference* reference) {
    return compositeOverlayStack(frame,width,height,bgr,nullptr,layers,layerCount,reference);
}
bool RenderMovieOverlayFloat(const SfmMovieFrame& frame,int width,int height,float* rgb,float* overlay,
                             const MovieFxLayer* layers,int layerCount) {
    return compositeOverlayStack(frame,width,height,rgb,overlay,layers,layerCount);
}

bool PreviewOverlayMaterial(const char *name,int frame,void *context,void(*send)(void*,const unsigned char*,int,int,bool,int,int,float,bool)){
    auto path=materialPath(name,".vmt");
    auto &surface=previewSurface;
    if(path.empty() || !send)return false;
    if(surface.name!=path && !readSurface(path,surface,false))return false;
    const int actual=frame<0?surface.frameAt(0.f):frame;
    if(!surface.select(actual))return false;
    send(context,surface.rgba.data(),surface.w,surface.h,surface.translucent,actual,
         surface.count,surface.rate,surface.noWrap);
    return true;
}
