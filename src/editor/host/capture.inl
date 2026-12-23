#include "view_shared.h"
#include "tier1/convar.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "overlays.h"
#include "materialsystem/imaterialsystem.h"
#include "movieobjects/dmeclip.h"
#include <algorithm>
#include <cstring>
#include <vector>
#include <memory>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cstdint>

static CDmElement *RenderSettings(CDmElement *root){
    auto settings=root?root->GetValueElement<CDmElement>("settings"):nullptr;
    return settings?settings->GetValueElement<CDmElement>("renderSettings"):nullptr;
}

static bool IsBlackMovieFrame(const SfmMovieFrame &frame){
    if(!frame.shot || std::strcmp(frame.shot->GetName(),"slug")==0)return true;
    if(frame.camera)return false;
    // The stock Heavy leader also uses unnamed or ordinary film clips
    // with neither a scene nor a camera. Preserve their overlay tracks.
    if(!frame.shot->GetScene(false))return true;
    // A film overlay can supply the whole picture for a camera-less shot.
    const auto overlay=frame.shot->GetValueElement<CDmElement>("materialOverlay");
    const char *material=overlay?overlay->GetValueString("material"):nullptr;
    return material && *material;
}
#ifdef SFM_QT_EDITOR
#include "models.h"
// Live particle world bounds, set by MovieEffects::connect (effects.inl).
static bool (*qtParticleWorldBounds)(void *dag,float *mins,float *maxs)=nullptr;
#include "render_profile.inl"
#include "gpu_profile.inl"
#include "progressive.inl"
#include "tile_view.inl"
#include "stereo_view.inl"
#include "view_framing.inl"
#include "film_resolve.inl"
#include "view_targets.inl"
#include "float_frame.inl"
#include "export_canvas.inl"
#include "exr_capture.inl"
#include "image_buffers.inl"
static bool capturedForExport=false;
static unsigned delayedColorFrames=0;
// Never retain DMX pointers beyond this evaluation. Any time-dependent
// composition needs the original evaluated frame, so read it immediately.
static bool NeedsMovieComposite(const SfmMovieFrame &frame){
    if(!frame.film || !frame.camera)return true;
    auto movieTime=frame.film->GetStartTime()+DmeTime_t(frame.globalTicks);
    auto movieMedia=frame.film->ToChildMediaTime(movieTime);
    for(auto clip:{frame.shot,frame.film})if(clip){
        auto overlay=clip->GetValueElement<CDmElement>("materialOverlay");
        auto material=overlay?overlay->GetValueString("material"):nullptr;
        if(material && *material && !overlay->GetValue<bool>("mute"))return true;
        auto time=clip==frame.shot?movieMedia:movieTime;
        if(time-clip->GetStartTime()<clip->GetValue<DmeTime_t>("fadeIn") ||
           clip->GetEndTime()-time<clip->GetValue<DmeTime_t>("fadeOut"))return true;
        CUtlVector<CDmeClip*> list;
        clip->FindClipsAtTime(DMECLIP_FX,clip==frame.shot?DmeTime_t(frame.shotTicks):movieMedia,DMESKIP_MUTED,list);
        // Material overlay, color correction, HSL grain and viewport FX
        // clips are composited by RenderMovieOverlay.
        for(int i=0;i<list.Count();++i)
            if(MovieFxClipRendered(list[i]))return true;
    }
    return false;
}
static bool DrainResolvedColor(IMaterialSystem *system,const char **failure,bool wait=true){
    const int frame=qtRequest.pendingReadback;
    if(frame<0)return true;
    auto &film=canvas.targets;
    auto &out=canvas.pendingFloats;
    if(out.queued()){
        const int w=canvas.width,h=canvas.height;
        int status=out.finish(w,h,wait);
        if(!status && !wait)return true;
        if(status!=1){if(failure)*failure="asynchronous floating-point readback failed";return false;}
        RenderProfile::Scope timer(RenderProfile::Canvas,true);
        out.splitLighting();
        // Only frames without a material overlay, FX or fade may be delayed.
        if(auto p=out.layer(Exr::Overlay))memset(p,0,size_t(w)*h*4*sizeof(float));
        qtRequest.pendingReadback=-1;
        if(QtFinishResolved(out.rgb.empty()?canvas.pendingPixels.data():nullptr,w,h,frame,
                            out.rgb.empty()?nullptr:out.rgb.data(),out.depth.empty()?nullptr:out.depth.data(),
                            out.passes.empty()?nullptr:out.passes.data()))return true;
        if(failure)*failure="previous floating-point frame cancelled or failed";
        return false;
    }
    if(!film.previousOutput || !canvas.direct() || system->GetThreadMode()!=MATERIAL_SINGLE_THREADED){
        if(failure)*failure="pending GPU color target unavailable";
        return false;
    }
    const int w=film.width,h=film.height;
    using FailureCount=unsigned (*)();
    static auto count=reinterpret_cast<FailureCount>(
        GetProcAddress(GetModuleHandleW(L"shaderapidx9.dll"),"SFMReadbackFailures"));
    const unsigned before=count?count():0;
    {
        RenderProfile::Scope timer(RenderProfile::Readback,true);
        bool copied=false;
        if(film.queued){
            int status=film.mapColor(film.transfer,canvas.pixels.data(),w,h,wait);
            if(!status){++film.busy;return true;}
            film.queued=false;
            if(status>0){copied=true;++film.mapped;}
            else film.queueColor=nullptr;
        }
        if(!copied){
            CMatRenderContextPtr ctx(system);
            if(!ctx){if(failure)*failure="no GPU context for pending output";return false;}
            Rect_t rect={0,0,w,h};
            ctx->PushRenderTargetAndViewport(film.previousOutput,0,0,w,h);
            ctx->ReadPixelsAndStretch(&rect,&rect,canvas.pixels.data(),IMAGE_FORMAT_BGR888,w*3);
            ctx->PopRenderTargetAndViewport();
        }
    }
    if(count && count()!=before){
        if(failure)*failure="delayed Direct3D color readback failed";
        return false;
    }
    qtRequest.pendingReadback=-1;
    RenderProfile::Scope timer(RenderProfile::Canvas,true);
    if(QtFinishResolved(canvas.pixels.data(),w,h,frame))return true;
    if(failure)*failure="previous export frame cancelled or failed";
    return false;
}
#endif

// Particle initializers can sample the light cache before the render pass.
// Give them the same light styles and cache budget as the film view.
class FilmLightingClock {
    using SetTime = void (*)(int, bool);
    SetTime setTime;
public:
    explicit FilmLightingClock(int ticks) {
        static auto update = reinterpret_cast<SetTime>(
            GetProcAddress(GetModuleHandleW(L"engine.dll"), "SFMFilmSampleTime"));
        setTime = update;
        if (setTime) setTime(ticks, true);
    }
    ~FilmLightingClock() {
        if (setTime) setTime(0, false);
    }
};

// Every geometry, AO and beauty pass for a sample must see the same time.
// Restore the live client and shader clocks on all exits, including failures.
#ifdef SFM_QT_EDITOR
// Film overlays and effects belong to the camera frame. Leave the picture
// around it as rendered.
static bool CompositeViewGate(const SfmMovieFrame &frame,const ViewFraming &framing,const MovieOverlayReference &reference,
                              std::vector<unsigned char> &bgr){
    if(!NeedsMovieComposite(frame))return true;
    if(framing.cropped())return RenderMovieOverlay(frame,framing.width,framing.height,bgr.data(),nullptr,0,&reference);
    const auto &gate=framing.gate;
    const size_t line=size_t(gate.width)*3,stride=size_t(framing.width)*3;
    std::vector<unsigned char> inside(line*gate.height);
    auto row=[&](int y){return bgr.data()+stride*(gate.y+y)+size_t(gate.x)*3;};
    for(int y=0;y<gate.height;++y)memcpy(inside.data()+line*y,row(y),line);
    if(!RenderMovieOverlay(frame,gate.width,gate.height,inside.data(),nullptr,0,&reference))return false;
    for(int y=0;y<gate.height;++y)memcpy(row(y),inside.data()+line*y,line);
    return true;
}
#endif
class FilmSampleClock {
    IMaterialSystem *system;
    float previous;
    FilmLightingClock lighting;
    using SetQueryWait = void (*)(bool);
    SetQueryWait setQueryWait = nullptr;
public:
    FilmSampleClock(IEngineTool *engine, IMaterialSystem *materials, int ticks)
        : system(materials), previous(engine->ClientTime()), lighting(ticks) {
#ifdef SFM_QT_EDITOR
        if (qtRequest.exporting)
#endif
        {
            static auto wait = reinterpret_cast<SetQueryWait>(
                GetProcAddress(GetModuleHandleW(L"shaderapidx9.dll"), "SFMWaitForFilmQueries"));
            setQueryWait = wait;
            if (setQueryWait) setQueryWait(true);
        }
        CMatRenderContextPtr ctx(system);
        if (ctx) ctx->UpdateGameTime(ticks * .0001f);
    }
    ~FilmSampleClock() {
        if (setQueryWait) setQueryWait(false);
        CMatRenderContextPtr ctx(system);
        if (ctx) ctx->UpdateGameTime(previous);
    }
};

// QAngle and FOV conventions from CMovieDoc::SetupView. The batch host
// captures the client view before VGUI and the hardware buffer swap.
static bool RenderMovieFrame(IEngineTool *engine, IMaterialSystem *system,
                             const SfmMovieFrame &frame,const char *prefix,const char **failure=nullptr,
                             int shutterOffset=0) {
#ifdef SFM_QT_EDITOR
    RenderProfile::Scope profile(RenderProfile::Frame,qtRequest.exporting);
#endif
    auto fail=[&](const char *reason){if(failure)*failure=reason;return false;};
    if(failure)*failure=nullptr;
    if(!system)return fail("material system unavailable");
    bool black=IsBlackMovieFrame(frame);
#ifdef SFM_QT_EDITOR
    // Publish a preview for a camera-less shot so the editor can add its
    // first camera. Keep the missing-camera error for actual exports.
    if(!frame.camera && !qtRequest.exporting && !prefix)black=true;
#endif
    if(!black && !frame.camera)return fail("shot has no scene camera");
#ifndef SFM_QT_EDITOR
    if(!prefix || !*prefix)return fail("missing sequence output path");
#endif
    int w=0,h=0;
    system->GetBackBufferDimensions(w,h);
    if(w<=0 || h<=0 || w>16384 || h>16384)return fail("invalid render buffer dimensions");
    // The original camera gate controls wide vs narrow framing even when
    // rendering to a portrait or ultrawide surface.
    const float cameraAspect=float(w)/h;
    const MovieOverlayReference renderSize={w,h};
    bool display=true,readback=true,pixelCopy=true;
    ITexture *sceneTarget=nullptr;
    std::vector<unsigned char> scratch;
#ifdef SFM_QT_EDITOR
    const bool offscreen=qtRequest.exporting && canvas.targets.ready;
    const ViewPass *pass=qtRequest.exporting?nullptr:views.current;
    auto &film=offscreen?canvas.targets:pass && pass->film?*pass->film:filmResolve;
    if(offscreen){w=film.width;h=film.height;}
    else if(pass){w=pass->framing.width;h=pass->framing.height;}
    const ViewFraming framing=pass?pass->framing:CameraFraming(w,h,cameraAspect);
    // Lengths in pixels, such as the bloom radius, keep their size relative
    // to the camera frame at any viewport size. Exports use output pixels.
    const float pixelScale=pass?float(framing.gate.height)/renderSize.height:1.f;
    const bool finalPass=!refinement.rendering || refinement.index+1==refinement.total;
    const bool floatColor=qtRequest.exporting && qtRequest.floatColor;
    const bool depth=qtRequest.exporting && qtRequest.depth;
    const bool canvasOutput=!prefix && qtRequest.exporting && canvas.count;
    if(!black && film.available(w,h))sceneTarget=film.sample;
    if(!black && (floatColor || depth) && (!film.floatOutput() || !sceneTarget))
        return fail("floating-point render target unavailable for HDR or depth export");
    // GPU accumulation needs no intermediate readbacks. The progress dialog
    // counts samples independently of presenting the finished image.
    display=!qtRequest.exporting || !sceneTarget || finalPass;
    const bool sharedBloom=canvasOutput && canvas.bloom.active;
    const bool bytes=display && !floatColor && !sharedBloom && !(black && canvasOutput);
    const bool delay=canvasOutput && bytes && sceneTarget && film.previousOutput && canvas.direct() &&
        !qtRequest.stereo && !depth && !qtRequest.secondPass && frame.frame+1<qtRequest.exportStop &&
        system->GetThreadMode()==MATERIAL_SINGLE_THREADED && !NeedsMovieComposite(frame);
    // Drain before reusing the CPU canvas for a synchronous frame, including
    // cuts to black, overlay frames and the final frame of the export.
    // Poll the previous GPU copy as refinement progresses. Before publishing
    // or touching the same CPU canvas again the previous frame must be done.
    // Float transfers use a second frame's storage, so a single-sample
    // render can submit its copies before waiting on the previous set.
    if(canvasOutput && !(display && canvas.pendingFloats.queued()) && (display || !(refinement.index&3)) &&
       !DrainResolvedColor(system,failure,display))return false;
    auto &bgr=offscreen && canvas.direct()?canvas.pixels:scratch;
#else
    const bool bytes=true;
    auto &bgr=scratch;
#endif
    if(bytes && bgr.empty())bgr.resize(size_t(w)*h*3);
    if(!black) {
        // SampleMovieFrame keeps globalTicks at the playhead even when it
        // evaluates shot-local channels at an offset within the shutter.
        FilmSampleClock clock(engine,system,frame.globalTicks+shutterOffset);
        CViewSetup view;
        view.x=view.y=0;
        view.width=w;view.height=h;
        view.m_flAspectRatio=cameraAspect;
        view.m_bOrtho=false;
        view.m_bRenderToSubrectOfLargerScreen=true;
        view.zNear=MAX(1.f,frame.camera->GetNearZ());
        view.zFar=frame.camera->GetFarZ();
        view.zNearViewmodel=1;
        view.zFarViewmodel=view.zFar;
        view.m_nMotionBlurMode=MOTION_BLUR_DISABLE;
        view.m_bDoDepthOfField=false;
        view.m_bDoBloomAndToneMapping=false;
        matrix3x4_t transform;
        frame.camera->GetAbsTransform(transform);
        MatrixAngles(transform,view.angles,view.origin);
        float fov=frame.camera->GetFOVx();
#ifdef SFM_QT_EDITOR
        if(qtRequest.fov>0)fov=qtRequest.fov;
        if(qtRequest.useWork){
            const auto &cam=qtRequest.work;
            view.origin.Init(cam.x,cam.y,cam.z);
            view.angles.Init(cam.pitch,cam.yaw,cam.roll);
            fov=cam.fov;
        }
#endif
        float t=tanf(DEG2RAD(fov)*.5f)*view.m_flAspectRatio*.75f;
        view.fov=view.fovViewmodel=RAD2DEG(2*atanf(t));
#ifdef SFM_QT_EDITOR
        if(canvasOutput && (qtRequest.exrPasses&Exr::geometry) &&
           (!refinement.rendering || refinement.index==refinement.total/2)){
            CMatRenderContextPtr ctx(system);
            if(!ctx || !CaptureExrGeometry(engine,ctx,film,view,transform,frame.camera,canvas.eye))
                return fail("cannot capture the requested EXR geometry layers");
        }
        if(qtRequest.exporting && canvas.count){
            if(!SetupPosterView(view,canvas.tile,transform,frame.camera,refinement))return fail("cannot set up export projection");
        }else if(!SetupFramedView(view,framing,transform,frame.camera,refinement,t))return fail("cannot set up viewport projection");
        const int eye=qtRequest.exporting?canvas.eye:qtRequest.useWork?0:qtRequest.previewEye;
        if(eye && !SetupStereoEye(view,frame.camera,eye) && qtRequest.exporting)return fail("cannot set up stereo eye projection");
#endif
        if(!view.origin.IsValid() || !view.angles.IsValid() || !(view.zFar>view.zNear && view.fov>0 && view.fov<180))
            return fail("invalid camera pose, clipping planes, or field of view");
        {
            CMatRenderContextPtr ctx(system);
            if(!ctx)return fail("material render context unavailable");
            auto old=ctx->GetToneMappingScaleLinear();
            // IFM scales the evaluated camera once per sample, including
            // shutter samples. The clip override replaces only the camera term.
            auto render=RenderSettings(frame.root);
            float sessionTone=render?render->GetValue<float>("toneMapScale",1.f):1.f;
            if(!std::isfinite(sessionTone) || sessionTone<0)sessionTone=1.f;
            float tone=frame.camera->GetToneMapScale();
#ifdef SFM_QT_EDITOR
            if(qtRequest.useWork){
                tone=1.f;
                // Looking through a light has no active DmeCamera.
                if(qtRequest.secondPass?qtRequest.secondaryLight:qtRequest.primaryLight)sessionTone=1.f;
            }else if(qtRequest.tone>=0)tone=qtRequest.tone;
#endif
            tone*=sessionTone;
            if(!std::isfinite(tone) || tone<0)tone=1.f;
            engine->SetMainView(view.origin,view.angles);
            auto cv=g_pCVar->FindVar("mat_force_tonemap_scale");
            float prev=cv?cv->GetFloat():0;
            if(cv) cv->SetValue(tone);
            static bool logged=false;
            if(!logged) {
                logged=true;
                if(auto f=fopen("sfm-movie.log","a")){
                    fprintf(f,"tone %g old %g HDR %d format %d bloom %g\n",tone,old.x,g_pMaterialSystemHardwareConfig?int(g_pMaterialSystemHardwareConfig->GetHDRType()):-1,int(system->GetBackBufferFormat()),frame.camera->GetBloomScale());
                    fclose(f);
                }
            }
            ctx->PushRenderTargetAndViewport(sceneTarget,0,0,w,h);
            ctx->SetToneMappingScaleLinear(Vector(tone,tone,tone));
#ifdef SFM_QT_EDITOR
            int occlusion=sceneTarget && film.aoReady && render?render->GetValue<int>("ambientOcclusionMode",1):0;
            if(occlusion<0 || occlusion>3)occlusion=0;
            bool only=occlusion && (render->HasAttribute("showAmbientOcclusion",AT_BOOL)?
                render->GetValue<bool>("showAmbientOcclusion"):render->GetValue<int>("showAmbientOcclusion")!=0);
            using WorldPass=void (*)(int);
            static auto worldPass=reinterpret_cast<WorldPass>(GetProcAddress(GetModuleHandleW(L"client.dll"),"SFMFilmWorldPass"));
            static bool share=!CommandLine()->FindParm("-sfm_separate_world_lists");
            bool paired=occlusion && !only && qtRequest.exporting && share && worldPass &&
                        system->GetThreadMode()==MATERIAL_SINGLE_THREADED;
            RenderProfile::GpuSample gpuTiming(qtRequest.exporting && sceneTarget && RenderProfile::details() && system->GetThreadMode()==MATERIAL_SINGLE_THREADED);
            static auto prep=reinterpret_cast<FilmPrep::Switch>(GetProcAddress(GetModuleHandleW(L"client.dll"),"SFMFilmPrepV1"));
            static const unsigned prepMode=CommandLine()->FindParm("-sfm_serial_prep")?1:2;
            const bool prepare=qtRequest.exporting && prep && system->GetThreadMode()==MATERIAL_SINGLE_THREADED;
            if(prepare)prep(prepMode,RenderProfile::details()?&RenderProfile::prep:nullptr,sizeof(RenderProfile::prep),RunMoviePrepRanges);
            // Glow visibility is measured per camera and read on a later frame.
            using FilmView=void (*)(int,int);
            static auto filmView=reinterpret_cast<FilmView>(GetProcAddress(GetModuleHandleW(L"client.dll"),"SFMFilmView"));
            if(filmView)filmView(pass && pass->second?1:0,pass?views.count:1);
            // Samples normally take their occlusion from the picture's own
            // draws. The rest render a normal view for it first.
            bool drawn=false;
            if(occlusion && film.beginInline(ctx,view,frame.camera,frame.shot,refinement.rendering?refinement.index:0,occlusion,only)){
                RenderProfile::Scope timer(RenderProfile::View,qtRequest.exporting);
                engine->RenderView(view,VIEW_CLEAR_COLOR|VIEW_CLEAR_DEPTH|VIEW_CLEAR_STENCIL,0);
                drawn=film.finishInline(frame.frame);
            }
            if(!drawn){
            if(paired)worldPass(1);
            if(occlusion){ RenderProfile::Scope timer(RenderProfile::Occlusion,qtRequest.exporting); film.occlude(engine,ctx,view,frame.camera,refinement.rendering?refinement.index:0,occlusion,only); }
            gpuTiming.mark(1);
            if(paired)worldPass(2);
            }
            if(!only && !drawn)
#endif
            {
#ifdef SFM_QT_EDITOR
                RenderProfile::Scope timer(RenderProfile::View,qtRequest.exporting);
#endif
                engine->RenderView(view,VIEW_CLEAR_COLOR|VIEW_CLEAR_DEPTH|VIEW_CLEAR_STENCIL,0);
            }
#ifdef SFM_QT_EDITOR
            gpuTiming.mark(2);
            if(paired)worldPass(0);
            if(filmView)filmView(0,1);
            if(prepare)prep(0,nullptr,0,nullptr);
            if(occlusion)film.clearOcclusion(ctx);
            // sfm_drawviewtarget draws in exports too, like the other debug draws.
            if(!only && !prefix){
                const bool authoredTargets=qtRequest.showViewTargets && !qtRequest.exporting;
                const bool debugTargets=MovieDebugVar("sfm_drawviewtarget");
                if(authoredTargets || debugTargets)DrawMovieViewTargets(ctx,view,authoredTargets,debugTargets);
            }
            // Retail draws these in the puppet and particle DrawModel, so
            // exports include them like the viewport.
            if(!only){
                std::vector<float> boxes;
                // dmegameparticlesystem.cpp:930 (sfm_draw_particlesystem_bbox).
                if(qtParticleWorldBounds && MovieDebugVar("sfm_draw_particlesystem_bbox"))
                    for(int i=0;i<frame.particleCount;++i){
                        float lo[3],hi[3];
                        if(frame.particles[i] && qtParticleWorldBounds(frame.particles[i],lo,hi)){
                            boxes.insert(boxes.end(),lo,lo+3);boxes.insert(boxes.end(),hi,hi+3);
                        }
                    }
                DrawMovieDebug(ctx,view,boxes.data(),int(boxes.size()/6));
            }
            if(sceneTarget){
                ctx->PopRenderTargetAndViewport();
                ctx->PushRenderTargetAndViewport(film.output,0,0,w,h);
                {
                    RenderProfile::Scope timer(RenderProfile::Resolve,qtRequest.exporting);
                    film.resolve(ctx,refinement.rendering?refinement.index:0,
                        only?0.f:refinement.rendering?refinement.bloom:frame.camera->GetBloomScale(),
                        refinement.rendering?refinement.bloomWidth:frame.camera->GetBloomWidth(),display && !sharedBloom,floatColor,pixelScale);
                }
                gpuTiming.mark(3);
                if(delay && film.queueColor){
                    film.queued=film.queueColor(&film.transfer,w,h);
                    if(!film.queued)film.queueColor=nullptr;
                }
                if(finalPass && sharedBloom){
                    auto result=film.full[refinement.rendering?refinement.index&1:0];
                    readback=canvas.floats.readSurface(ctx,result,w,h);
                    canvas.bloom.amount=only?0.f:refinement.bloom;
                }else if(finalPass && (floatColor || depth)){
                    auto &out=canvas.floats;
                    auto read=[&](ITexture *target,float *dst,int channels,int component=0){
                        return out.read(ctx,target,w,h,canvas.width,canvas.height,canvas.tile,
                                        canvas.strideX,canvas.strideY,canvas.scale,dst,channels,component);
                    };
                    auto result=film.full[refinement.rendering?refinement.index&1:0];
                    if(floatColor && !out.queue(ctx,film.sample,w,h,FloatFrame::Beauty))
                        readback=read(film.sample,out.rgb.data(),3);
                    if(readback && (depth || out.sharp()) && !out.queue(ctx,result,w,h,FloatFrame::Accum)){
                        if(depth)readback=read(result,out.depth.data(),1,3);
                        if(readback && out.sharp())readback=read(result,out.sharp(),3);
                    }
                }
            }
#endif
            Rect_t rect={0,0,w,h};
            if(bytes
#ifdef SFM_QT_EDITOR
               && !delay
#endif
            ){
                using FailureCount=unsigned (*)();
                static const auto count=reinterpret_cast<FailureCount>(
                    GetProcAddress(GetModuleHandleW(L"shaderapidx9.dll"),"SFMReadbackFailures"));
                const unsigned before=count?count():0;
                {
#ifdef SFM_QT_EDITOR
                    RenderProfile::Scope timer(RenderProfile::Readback,qtRequest.exporting);
#endif
                    ctx->ReadPixelsAndStretch(&rect,&rect,bgr.data(),IMAGE_FORMAT_BGR888,w*3);
                }
                pixelCopy=!count || count()==before;
            }
            ctx->PopRenderTargetAndViewport();
            ctx->SetToneMappingScaleLinear(old);
            if(cv)cv->SetValue(prev);
        }
    }
    if(!pixelCopy)return fail("Direct3D pixel readback failed; see the readback warning in the console");
    // Apply the IFM integer-combine display transfer after the 3D
    // sample and before composing display-referred film overlays.
#ifdef SFM_QT_EDITOR
    if(!readback)return fail("floating-point color or depth readback failed");
    if(canvasOutput && display && canvas.pendingFloats.queued() && !DrainResolvedColor(system,failure))return false;
    if(canvasOutput && display && canvas.floats.queued()){
        if(!qtRequest.secondPass && frame.frame+1<qtRequest.exportStop && !NeedsMovieComposite(frame) &&
           QtQueueResolved(frame.frame)){
            std::swap(canvas.pendingFloats,canvas.floats);
            if(!floatColor)canvas.pendingPixels.swap(canvas.pixels);
            capturedForExport=true;
            return true;
        }
        if(canvas.floats.finish(w,h,true)!=1)return fail("floating-point surface mapping failed");
    }
    if(delay){
        // Retain the previous output as a fallback until the copy is mapped.
        if(!QtQueueResolved(frame.frame))return fail("cannot queue resolved frame");
        std::swap(film.output,film.previousOutput);
        ++delayedColorFrames;
        capturedForExport=true;
        return true;
    }
    if(!display){canvas.progress(refinement.index+1,refinement.total);capturedForExport=canvasOutput;return true;}
    if(sceneTarget){ /* already display-referred */ }
    else if(!black && refinement.rendering){
        if(!refinement.combine(bgr,w,h))return fail("cannot combine progressive samples");
    }else
#endif
    if(!black) {
        unsigned char lut[256];
        for(int i=0;i<256;++i) {
            float x=i/255.f;
            float y=x<=0.0031308f?12.92f*x:1.055f*powf(x,1.f/2.4f)-0.055f;
            lut[i]=static_cast<unsigned char>(255.f*y+0.5f);
        }
        for(auto &v:bgr)v=lut[v];
    }
#ifdef SFM_QT_EDITOR
    if(canvasOutput){
        RenderProfile::Scope timer(RenderProfile::Canvas,true);
        if(!canvas.append(frame,bgr.data(),w,h,refinement.rendering?refinement.index+1:1,refinement.rendering?refinement.total:1))
            return fail("frame assembly or output overlay failed");
        capturedForExport=true;
        return true;
    }
    if(pass){
        if(!qtRequest.useWork && !CompositeViewGate(frame,framing,renderSize,bgr))return fail("cannot composite the output overlay");
    }else if(!qtRequest.useWork)
#endif
    if(!RenderMovieOverlay(frame,w,h,bgr.data()))return fail("cannot composite the output overlay");
#ifdef SFM_QT_EDITOR
    if(!prefix){QtPresent(bgr.data(),framing,frame.frame,qtRequest.secondPass,refinement.rendering?refinement.index+1:1,refinement.rendering?refinement.total:1);return true;}
#endif
    char path[MAX_PATH];
    if(_snprintf_s(path,sizeof path,_TRUNCATE,"%s%06d.tga",prefix,frame.frame)<0)return fail("sequence path is too long");
    unsigned char header[18]={0,0,2};
    header[12]=w&255;header[13]=w>>8;
    header[14]=h&255;header[15]=h>>8;
    header[16]=24;header[17]=0x20;
    int fd=_open(path,_O_CREAT|_O_WRONLY|_O_EXCL|_O_BINARY,_S_IREAD|_S_IWRITE);
    if(fd<0)return fail("cannot create the output TGA");
    bool ok=_write(fd,header,sizeof header)==sizeof header && _write(fd,bgr.data(),unsigned(bgr.size()))==int(bgr.size());
    if(_close(fd)!=0) ok=false;
    if(!ok)_unlink(path);
    return ok?true:fail("cannot write the output TGA");
}
