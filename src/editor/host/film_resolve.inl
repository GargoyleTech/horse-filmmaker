// Film resolve uses the existing SFM shaders. Keep scene rendering and the
// averaging passes on the GPU until the final display-referred readback.
#include "materialsystem/itexture.h"
#include "materialsystem/imaterialvar.h"
#include "tier1/KeyValues.h"
#include "materialsystem/imesh.h"
#include "renderparm.h"
#include "sfm_renderparm.h"
#include "../../render/dx11/film_passes.h"
#include <string>
struct FilmTargetOptions {
    bool exporting=false;           // Final frames, not a preview.
    bool pipeline=false,halfColor=false,asyncCopy=false;
    bool nativePasses=false;        // Only the final bytes are read back.
};
struct FilmResolve {
    ITexture *sample=nullptr,*full[2]={},*half[2]={};
    IMaterial *average=nullptr,*shape=nullptr,*blurX=nullptr,*blurY=nullptr,*combine=nullptr;
    IMaterialVar *previous=nullptr,*weights=nullptr,*image=nullptr,*sharp=nullptr,*amount=nullptr,*sigmaX=nullptr,*sigmaY=nullptr;
    ITexture *normals=nullptr,*mask=nullptr;
    IMaterial *ao=nullptr;
    IMaterialVar *jitter=nullptr,*eyePos=nullptr,*eyeDir=nullptr,*farZ=nullptr,*bias=nullptr,
        *strength=nullptr,*radius=nullptr,*viewProj=nullptr,*aoMode=nullptr;
    IMaterialVar *horizonSet=nullptr;
    bool aoReady=false,progressiveAO=false;
    int width=0,height=0;
    bool ready=false;
    // The startup set shares the window's size and depth buffer and resolves
    // to the swap chain. A private set has an owner, which names its targets
    // and materials, any size, and a matching byte target so the final combine
    // never touches the window.
    ITexture *output=nullptr,*previousOutput=nullptr;
    std::string owner;
    FilmTargetOptions options;
    bool hdr=false;
    unsigned generation=0;
    using QueueColor=bool (*)(void **,int,int);
    using MapColor=int (*)(void *,unsigned char *,int,int,bool);
    QueueColor queueColor=nullptr;
    MapColor mapColor=nullptr;
    void *transfer=nullptr;
    bool queued=false;
    unsigned mapped=0,busy=0;
    // Export passes of the Direct3D 11 renderer. Null when the frame has to
    // go through the materials above.
    SfmFilmPasses *native=nullptr;
    bool collecting=false;
    // Null when the client cannot mark the opaque part of a view.
    using OpaqueHook=void (*)(void (*)(void *,int),void *);
    OpaqueHook hookOpaque=nullptr;
    const void *refused=nullptr,*inlineShot=nullptr;
    SfmOcclusion opaque={};

    void release(){
        if(transfer){
            if(auto f=fopen("sfm-movie.log","a")){
                fprintf(f,"[SFM canvas] mapped %u color frames, deferred %u busy reads\n",mapped,busy);
                fclose(f);
            }
            mapColor(transfer,nullptr,0,0,false);
        }
        transfer=nullptr;queueColor=nullptr;mapColor=nullptr;queued=false;mapped=busy=0;
        if(native)native->release();
        native=nullptr;hookOpaque=nullptr;collecting=false;
        refused=inlineShot=nullptr;
        horizonSet=nullptr;
        ready=aoReady=false;
        for(auto p:{&average,&shape,&blurX,&blurY,&combine,&ao}){
            if(!*p)continue;
            (*p)->DecrementReferenceCount();
            if(!owner.empty())(*p)->DeleteIfUnreferenced();
            *p=nullptr;
        }
        for(auto p:{&sample,&full[0],&full[1],&half[0],&half[1],&mask,&normals,&output,&previousOutput}){
            if(!*p)continue;
            (*p)->DecrementReferenceCount();
            if(!owner.empty())(*p)->DeleteIfUnreferenced();
            *p=nullptr;
        }
        owner.clear();width=height=0;
    }
    static bool floatPipeline(){
        return g_pMaterialSystemHardwareConfig && g_pMaterialSystemHardwareConfig->GetHDRType()==HDR_TYPE_FLOAT;
    }
    // Why a private set of this size cannot be made, or null.
    static const char *limit(int w,int h,uint64_t budget){
        auto hw=g_pMaterialSystemHardwareConfig;
        if(!hw)return "GPU resolve unavailable";
        const int ratio=hw->MaxTextureAspectRatio();
        if(w>hw->MaxTextureWidth() || h>hw->MaxTextureHeight() ||
           (ratio>0 && MAX(w,h)>int64_t(ratio)*MIN(w,h)))return "texture limits";
        const bool hdr=floatPipeline();
        // ImageLoader::GetMemRequired uses a signed int per texture.
        const uint64_t pixels=uint64_t(w)*h;
        if(pixels*(hdr?16:8)>INT_MAX)return "surface byte limit";
        return bytes(w,h)>budget?"target memory budget":nullptr;
    }
    // HDR uses four full RGBA32F surfaces, two depth surfaces, a mask and
    // byte output. Both modes have two half-size passes.
    static uint64_t bytes(int w,int h){
        const bool hdr=floatPipeline();
        return uint64_t(w)*h*(hdr?80:28)+uint64_t(w/2)*(h/2)*(hdr?32:16);
    }
    // What the renderer's own passes keep besides: eight samples, two sums and
    // the normals.
    static uint64_t nativeBytes(int w,int h,bool halfColor){
        return uint64_t(w)*h*(8*(halfColor?8:16)+2*16+8);
    }
    // Leave room for scene resources. Limit extra surfaces to 768 MiB when
    // the backend cannot report a budget.
    static uint64_t memoryBudget(){
        using MemoryQuery=bool (*)(uint64_t *);
        static const auto query=reinterpret_cast<MemoryQuery>(
            GetProcAddress(GetModuleHandleW(L"shaderapidx9.dll"),"SFMAvailableTextureMemory"));
        uint64_t available=0;
        return query && query(&available)?available*3/4:768ull*1024*1024;
    }
    bool floatOutput()const{
        return ready && floatPipeline() &&
            sample->GetImageFormat()==IMAGE_FORMAT_RGBA32323232F &&
            full[0]->GetImageFormat()==IMAGE_FORMAT_RGBA32323232F &&
            full[1]->GetImageFormat()==IMAGE_FORMAT_RGBA32323232F;
    }
    // The startup set. It cycles every device resource, so never at runtime.
    bool init(IMaterialSystem *sys){
        if(!sys)return false;
        sys->GetBackBufferDimensions(width,height);
        return allocate(sys) && bind(sys);
    }
    bool init(IMaterialSystem *sys,const char *name,int w,int h,const FilmTargetOptions &how=FilmTargetOptions()){
        if(!sys)return false;
        owner=name;options=how;width=w;height=h;
        return allocate(sys) && bind(sys);
    }
    // Gives a private preview set this size. Targets are resized in place, so
    // the materials and every pointer to them stay valid. The accumulated
    // samples are lost. Call between views on the render thread.
    bool fit(IMaterialSystem *sys,const char *name,int w,int h){
        if(ready && (hdr!=floatPipeline() || owner!=name))release();
        if(available(w,h))return true;
        // The current surfaces are freed before the new ones are made.
        const uint64_t held=ready?bytes(width,height):0;
        if(limit(w,h,memoryBudget()+held)){release();return false;}
        sys->Flush();
        if(!ready)return init(sys,name,w,h);
        width=w;height=h;
        if(allocate(sys))return true;
        release();return false;
    }
private:
    bool allocate(IMaterialSystem *sys){
        if(CommandLine()->CheckParm("-sfm_cpu_resolve"))return false;
        if(width<2 || height<2)return false;
        const bool isPrivate=!owner.empty();
        hdr=floatPipeline();
        const ImageFormat accum=hdr?IMAGE_FORMAT_RGBA32323232F:IMAGE_FORMAT_RGBA16161616F;
        const ImageFormat transient=options.halfColor?IMAGE_FORMAT_RGBA16161616F:accum;
        const ImageFormat color=sys->GetBackBufferFormat();
        using CreateTarget=ITexture *(*)(const char *,int,int,ImageFormat,bool,bool);
        static const auto create=reinterpret_cast<CreateTarget>(
            GetProcAddress(GetModuleHandleW(L"materialsystem.dll"),"SFMCreateExportTarget"));
        if(isPrivate && !create)return false;

        bool ok=true;
        auto target=[&](ITexture *&slot,const char *name,ImageFormat format,bool depth=false,bool reduced=false){
            if(!ok)return;
            const int tw=reduced?width/2:width,th=reduced?height/2:height;
            ITexture *tex;
            const std::string id=(isPrivate?"_rt_SFMExport_"+owner+"_":std::string("_rt_IFM_"))+name;
            if(isPrivate){
                // An existing name is resized and returns the same texture.
                tex=create(id.c_str(),tw,th,format,depth,reduced);
            }else{
                tex=sys->CreateNamedRenderTargetTextureEx2(id.c_str(),tw,th,RT_SIZE_OFFSCREEN,format,
                    depth?MATERIAL_RT_DEPTH_SHARED:MATERIAL_RT_DEPTH_NONE,
                    TEXTUREFLAGS_CLAMPS|TEXTUREFLAGS_CLAMPT|(reduced?0:TEXTUREFLAGS_POINTSAMPLE));
            }
            if(slot)ok=tex==slot;
            else if((slot=tex)!=nullptr)tex->IncrementReferenceCount();
            ok=ok && tex && !tex->IsError() && tex->GetActualWidth()==tw && tex->GetActualHeight()==th;
        };
        if(!isPrivate)sys->BeginRenderTargetAllocation();
        target(sample,"Accum_Sample",hdr?transient:color,true);
        target(full[0],"Ping",accum);
        target(full[1],"Pong",accum);
        target(half[0],"Accum_HalfSize0",transient,false,true);
        target(half[1],"Accum_HalfSize1",transient,false,true);
        if(isPrivate)target(output,"Color",color);
        if(ok && hdr){
            target(normals,"Front_ND_Buffer",accum,true);
            target(mask,"Padded_Temp",color);
            // The startup set still works without ambient occlusion.
            aoReady=ok;
            if(!isPrivate)ok=true;
        }
        if(!isPrivate)sys->EndRenderTargetAllocation();
        if(!ok){release();return false;}
        if(options.pipeline){
            target(previousOutput,"ColorPrevious",color);
            if(!ok || previousOutput==output){
                if(previousOutput){
                    previousOutput->DecrementReferenceCount();
                    previousOutput->DeleteIfUnreferenced();
                }
                previousOutput=nullptr;
                ok=true;
            }
        }
        if(options.nativePasses){
            using Passes=SfmFilmPasses *(*)();
            auto passes=reinterpret_cast<Passes>(GetProcAddress(GetModuleHandleW(L"shaderapidx9.dll"),"SFMFilmPasses"));
            native=passes?passes():nullptr;
            if(native && !CommandLine()->FindParm("-sfm_normal_view"))
                hookOpaque=reinterpret_cast<OpaqueHook>(GetProcAddress(GetModuleHandleW(L"client.dll"),"SFMFilmOpaque"));
        }
        if(previousOutput && options.asyncCopy){
            HMODULE api=GetModuleHandleW(L"shaderapidx9.dll");
            mapColor=reinterpret_cast<MapColor>(GetProcAddress(api,"SFMMapFilmColor"));
            if(mapColor)queueColor=reinterpret_cast<QueueColor>(GetProcAddress(api,"SFMQueueFilmColor"));
        }
        return true;
    }
    bool bind(IMaterialSystem *sys){
        auto material=[&](const char *name,KeyValues *kv){
            const std::string id="ifm_"+(owner.empty()?std::string("qt"):owner)+"_"+name;
            return sys->CreateMaterial(id.c_str(),kv);
        };
        auto a=new KeyValues("accumbuff4sample");
        a->SetInt("$sfm_pair",1);
        a->SetString("$texture0",sample->GetName());a->SetString("$texture1",full[1]->GetName());
        a->SetString("$texture2",sample->GetName());a->SetString("$texture3",sample->GetName());
        a->SetString("$weights","[1 0 0 0]");
        average=material("average",a);
        auto filter=[&](const char *name,const char *shader,ITexture *source){
            auto kv=new KeyValues(shader);
            kv->SetString("$basetexture",source->GetName());
            kv->SetFloat("$bloomwidth",4.5f);
            return material(name,kv);
        };
        shape=filter("shape","sfm_shape_shader",full[0]);
        blurX=filter("x","sfm_blurfilterx_shader",half[0]);
        blurY=filter("y","sfm_blurfiltery_shader",half[1]);
        auto c=new KeyValues("sfm_integercombine_shader");
        c->SetString("$originaltexture",full[0]->GetName());
        c->SetString("$blurredtexture",half[0]->GetName());
        c->SetString("$bloomamount","[0.28 0 0 0]");
        // The Qt viewport consumes sRGB pixels. Perform the transfer once.
        c->SetInt("$isfloat",1);
        combine=material("combine",c);
        if(aoReady){
            auto kv=new KeyValues("sfm_ambientocclusion_shader");
            // Alternating halves of the directions between samples are within
            // the noise of the frame, and this is the largest export pass.
            progressiveAO=options.exporting && !CommandLine()->FindParm("-sfm_full_ao") &&
                (native || CommandLine()->FindParm("-sfm_progressive_ao"));
            kv->SetInt("$horizonset",0);
            kv->SetString("$frontndtexture",normals->GetName());
            ao=material("occlusion",kv);
        }
        if(!findVariables()){release();return false;}
        ready=true;return true;
    }
    bool findVariables(){
        // Material reloads replace the IMaterialVar instances of a live material.
        generation=MovieMaterialGeneration();
        bool ok=true;
        auto var=[&](IMaterial *m,const char *name){
            bool found=false;
            auto result=m && !m->IsErrorMaterial()?m->FindVar(name,&found,false):nullptr;
            if(!found || !result)ok=false;
            return result;
        };
        previous=var(average,"$texture1");weights=var(average,"$weights");
        image=var(shape,"$basetexture");sigmaX=var(blurX,"$bloomwidth");sigmaY=var(blurY,"$bloomwidth");
        sharp=var(combine,"$originaltexture");amount=var(combine,"$bloomamount");
        if(!ok)return false;
        if(aoReady){
            if(progressiveAO)horizonSet=var(ao,"$horizonset");
            jitter=var(ao,"$jitterseed");eyePos=var(ao,"$eyeposznear");eyeDir=var(ao,"$eyedir");
            farZ=var(ao,"$farz");bias=var(ao,"$bias");strength=var(ao,"$strength");
            radius=var(ao,"$radius");viewProj=var(ao,"$viewproj");aoMode=var(ao,"$aomode");
            aoReady=ok;
            if(!owner.empty() && !ok)return false;
        }
        return true;
    }
public:
    // Returns whether the renderer kept only what its own occlusion pass needs.
    bool normalView(IEngineTool *engine,IMatRenderContext *ctx,CViewSetup view,SfmFilmPasses *passes=nullptr){
        view.m_bDrawWorldNormal=true;
        view.m_bCullFrontFaces=false;
        struct NormalPassGuard{
            NormalPassGuard(){SetMovieNormalPass(true);}
            ~NormalPassGuard(){SetMovieNormalPass(false);}
        } normalPass;
        ctx->PushRenderTargetAndViewport(normals,0,0,width,height);
        const bool reduced=passes && passes->beginNormals();
        {
            RenderProfile::Scope geometry(RenderProfile::NormalView,options.exporting);
            engine->RenderView(view,VIEW_CLEAR_COLOR|VIEW_CLEAR_DEPTH|VIEW_CLEAR_STENCIL,0);
        }
        ctx->PopRenderTargetAndViewport();
        return reduced;
    }
    // Whether this view goes without a normal view of its own. The renderer
    // then draws the opaque part of the picture twice, the first time for the
    // occlusion. finishInline tells if that worked. If not, call occlude and
    // draw the picture again. That stays so for the rest of the shot, or each
    // of its samples would be drawn once in vain.
    bool beginInline(IMatRenderContext *ctx,const CViewSetup &view,CDmeCamera *cam,const void *shot,int index,int mode,bool isolate){
        if(!hookOpaque || refused==shot || !reducedOcclusion(mode,isolate))return false;
        // Hardware morphs are rendered to a texture first, which the first of
        // the two times leaves out.
        static ConVar *morphs=g_pCVar->FindVar("r_hwmorph");
        if(morphs && morphs->GetBool())return false;
        inlineShot=shot;
        ctx->PushRenderTargetAndViewport(mask,0,0,width,height);
        const bool ok=native->useMask();
        ctx->PopRenderTargetAndViewport();
        if(!ok)return false;
        opaque=occlusionFor(view,cam,index,mode,isolate);
        bindOcclusion(ctx,cam);
        hookOpaque([](void *self,int begin){
            auto &film=*static_cast<FilmResolve*>(self);
            if(begin)film.native->beginOpaque();
            else film.native->endOpaque(film.opaque);
        },this);
        return true;
    }
    bool finishInline(int frame){
        hookOpaque(nullptr,nullptr);
        if(native->opaqueFinished())return true;
        refused=inlineShot;
        if(auto f=fopen("sfm-movie.log","a")){
            fprintf(f,"[SFM canvas] frame %d and the rest of its shot need separate normal views\n",frame);
            fclose(f);
        }
        return false;
    }
private:
    bool reducedOcclusion(int mode,bool isolate)const{
        static const bool hemisphere=CommandLine()->FindParm("-sfm_fast_ao")!=0;
        return native && mode==1 && !isolate && !hemisphere;
    }
    // Each pass uses a different noise offset. Avoid changing the engine
    // random stream while scrubbing or exporting.
    static float noiseSeed(int index){return float((unsigned(index)*2654435769u)>>8)*(1.f/16777216.f);}
    int horizonsFor(int index,int mode,bool isolate)const{
        return progressiveAO && refinement.rendering && refinement.total>=32 && !isolate && mode==1?1+(index&1):0;
    }
    // From the eye to the far plane, through a point of the image.
    struct EyeRays{
        Vector f,r,u;
        const CViewSetup &view;
        explicit EyeRays(const CViewSetup &v):view(v){
            AngleVectors(view.angles,&f,&r,&u);
            const float tx=view.zFar*tanf(DEG2RAD(.5f*view.fov));
            f*=view.zFar;r*=tx;u*=tx/view.m_flAspectRatio;
        }
        Vector operator()(float x,float y)const{
            float a=x,c=y;
            if(view.m_bOffCenter){
                a=x<0?2*view.m_flOffCenterLeft-1:2*view.m_flOffCenterRight-1;
                c=y<0?2*view.m_flOffCenterBottom-1:2*view.m_flOffCenterTop-1;
            }
            return Vector(f+r*a+u*c);
        }
    };
    SfmOcclusion occlusionFor(const CViewSetup &view,CDmeCamera *cam,int index,int mode,bool isolate)const{
        SfmOcclusion how={};
        const EyeRays ray(view);
        const Vector first=ray(-1,1);
        const Vector dx=(ray(1,1)-first)/float(width),dy=(ray(-1,-1)-first)/float(height);
        const Vector center=first+(dx+dy)*.5f;
        for(int i=0;i<3;++i){how.ray[i]=center[i];how.stepX[i]=dx[i];how.stepY[i]=dy[i];}
        how.zNear=view.zNear;how.zFar=view.zFar;
        // The material hashes its seed the same way, to a texel of a
        // noise texture with 32 rows and columns.
        const int texel=int(fmod(noiseSeed(index),1.f)*32*32);
        how.noise[0]=(texel/32)/32.f;how.noise[1]=(texel%32)/32.f;
        how.horizonSet=horizonsFor(index,mode,isolate);
        how.radius=MAX(cam->GetAORadius(),.00001f);
        how.bias=cam->GetAOBias()*view.zFar;
        how.strength=MAX(cam->GetAOStrength(),.00001f);
        return how;
    }
    // The materials of the picture read the mask from here on.
    void bindOcclusion(IMatRenderContext *ctx,CDmeCamera *cam){
        ctx->SetTextureRenderingParameter(TEXTURE_RENDERPARM_AMBIENT_OCCLUSION,mask);
        // IFM normalizes the current camera's RGB bytes directly. The
        // isolated AO view remains a grayscale visibility mask.
        Color tint=cam->GetValue<Color>("SSAOTint",Color(0,0,0,255));
        ctx->SetVectorRenderingParameter(VECTOR_RENDERPARM_AMBIENT_OCCLUSION_TINT,
            Vector(tint.r()/255.f,tint.g()/255.f,tint.b()/255.f));
    }
public:
    // The SFM occlusion vertex shader needs a world-space eye ray for
    // each corner in addition to screen UVs. Preserve the shifted frustum
    // across aperture samples and subpixel jitter.
    void occlude(IEngineTool *engine,IMatRenderContext *ctx,CViewSetup view,CDmeCamera *cam,int index,int mode,bool isolate){
        if(generation!=MovieMaterialGeneration() && !findVariables())return;
        const bool reduced=normalView(engine,ctx,view,reducedOcclusion(mode,isolate)?native:nullptr);
        if(reduced){
            ctx->PushRenderTargetAndViewport(mask,0,0,width,height);
            native->occlude(occlusionFor(view,cam,index,mode,isolate));
            ctx->PopRenderTargetAndViewport();
            bindOcclusion(ctx,cam);
            return;
        }
        VMatrix matrix;
        engine->GetWorldToScreenMatrixForView(view,&matrix);
        Vector f;
        AngleVectors(view.angles,&f);
        auto eye=view.origin;
        auto inv=f/view.zFar;
        jitter->SetFloatValue(noiseSeed(index));
        if(horizonSet)horizonSet->SetIntValue(horizonsFor(index,mode,isolate));
        eyePos->SetVecValue(eye.x,eye.y,eye.z,view.zNear);
        eyeDir->SetVecValue(inv.x,inv.y,inv.z,1.f);
        farZ->SetFloatValue(view.zFar);
        bias->SetFloatValue(cam->GetAOBias());
        strength->SetFloatValue(MAX(cam->GetAOStrength(),.00001f));
        radius->SetFloatValue(MAX(cam->GetAORadius(),.00001f));
        viewProj->SetMatrixValue(matrix);
        aoMode->SetIntValue(mode-1);
        if(!isolate)ctx->PushRenderTargetAndViewport(mask,0,0,width,height);
        const EyeRays eyeRay(view);
        ctx->Bind(ao);
        IMesh *mesh=ctx->GetDynamicMesh();
        CMeshBuilder b;b.Begin(mesh,MATERIAL_QUADS,1);
        auto corner=[&](float x,float y){
            Vector ray=eyeRay(x,y);
            b.Position3f(x,y,.5f);
            b.TexCoord2f(0,(x+1)*.5f+.5f/width,(1-y)*.5f+.5f/height);
            b.TexCoord3fv(1,ray.Base());b.TexCoord3f(2,0,0,0);
            b.AdvanceVertex();
        };
        corner(-1,1);corner(-1,-1);corner(1,-1);corner(1,1);
        b.End();mesh->Draw();
        if(!isolate){
            ctx->PopRenderTargetAndViewport();
            bindOcclusion(ctx,cam);
        }
    }
    void clearOcclusion(IMatRenderContext *ctx){
        ctx->SetTextureRenderingParameter(TEXTURE_RENDERPARM_AMBIENT_OCCLUSION,nullptr);
        ctx->SetVectorRenderingParameter(VECTOR_RENDERPARM_AMBIENT_OCCLUSION_TINT,Vector(0,0,0));
    }
    bool available(int w,int h)const{return ready && w==width && h==height;}
    // The bloom blur stops at 17 texels, which cuts off a wide one. Scale the
    // spread it really has, not its nominal sigma, or the bloom would look
    // wider in a small viewport than in the export. Variances of repeated
    // blurs add up, so a large viewport repeats a narrower one.
    static void scaleBlur(float pixelScale,float *sigma,int *repeat){
        auto spread=[](double s){
            double sum=1,moment=0;
            for(int x=1;x<=17;++x){
                const double weight=2*exp(-x*x/(2*s*s));
                sum+=weight;moment+=weight*x*x;
            }
            return moment/sum;
        };
        const double target=spread(MAX(*sigma,.01f))*pixelScale*pixelScale;
        const double smooth=spread(6.8);    // Hardly cut off.
        if(pixelScale>1 && target>smooth)*repeat=clamp(int(ceil(target/smooth)),2,32);
        double low=.01,high=200;
        for(int i=0;i<40;++i){
            const double middle=(low+high)*.5;
            (spread(middle)*(*repeat)<target?low:high)=middle;
        }
        *sigma=float(high);
    }
    void resolve(IMatRenderContext *ctx,int index,float scale,float radius,bool display,bool floating,float pixelScale=1){
        if(generation!=MovieMaterialGeneration() && !findVariables())return;
        auto draw=[&](ITexture *dest,IMaterial *pass,int w,int h){
            ctx->PushRenderTargetAndViewport(dest,0,0,w,h);
            ctx->DrawScreenSpaceRectangle(pass,0,0,w,h,0,0,float(w-1),float(h-1),w,h);
            ctx->PopRenderTargetAndViewport();
        };
        auto result=full[index&1];
        if(!index)collecting=native!=nullptr;
        if(collecting){
            ctx->PushRenderTargetAndViewport(sample,0,0,width,height);
            collecting=native->collect(index);
            ctx->PopRenderTargetAndViewport();
            if(collecting && display){
                ctx->PushRenderTargetAndViewport(result,0,0,width,height);
                collecting=native->average();
                ctx->PopRenderTargetAndViewport();
            }
        }
        if(!collecting){
            float weight=1.f/(index+1);
            previous->SetTextureValue(index?full[(index+1)&1]:sample);
            weights->SetVecValue(weight,1.f-weight,0.f,0.f);
            draw(result,average,width,height);
        }
        if(!display)return;
        image->SetTextureValue(result);
        draw(half[0],shape,width/2,height/2);
        if(scale>0 && radius>.001f){
            float sigma=radius*.5f;
            int repeat=1;
            if(pixelScale!=1)scaleBlur(pixelScale,&sigma,&repeat);
            sigmaX->SetFloatValue(sigma);sigmaY->SetFloatValue(sigma);
            for(int i=0;i<repeat;++i){
                draw(half[1],blurX,width/2,height/2);
                draw(half[0],blurY,width/2,height/2);
            }
        }
        sharp->SetTextureValue(result);
        amount->SetVecValue(scale,0.f,0.f,0.f);
        // The completed resolve no longer needs the current scene sample.
        // Reuse its float surface for PFM so values above one survive.
        draw(floating?sample:output,combine,width,height);
    }
};
static FilmResolve filmResolve;
