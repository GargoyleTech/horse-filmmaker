#include "toolframework/itooldictionary.h"
#include "toolframework/itoolsystem.h"
#include "toolframework/ienginetool.h"
#include "tier0/icommandline.h"
#include "movieobjects/dmecamera.h"
#include "movie_host.h"
#include "movie_diagnostics.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <climits>
#include <string>
#include <vector>
#include "movieobjects/dmetrack.h"
#ifdef SFM_QT_EDITOR
#include "editor.h"
#include "../abi/export_team.h"
#include "sfm_version.h"
static EditorRequest qtRequest{};
#include "session.inl"
#include "console_host.inl"
#include "map_host.inl"
#include "demo_host.inl"
#endif
#include "capture.inl"
#ifdef SFM_QT_EDITOR
#include "game_player.inl"
#include "game_clock.inl"
#include "game_entities.inl"
#endif
#include "materialsystem/imaterialproxy.h"
#include "materialsystem/imaterialvar.h"
#include "tier1/KeyValues.h"

// Native IFM blit proxy backed by SDK methods.
class MovieBlit final : public IMaterialProxy {
    IMaterial *material=nullptr;
    IMaterialVar *a=nullptr,*b=nullptr,*weights=nullptr;
public:
    bool Init(IMaterial *m,KeyValues*) override {
        material=m;
        bool ok=false;
        a=m->FindVar("$TEXTURE0",&ok,false);
        if(!ok)return false;
        b=m->FindVar("$TEXTURE1",&ok,false);
        if(!ok)return false;
        weights=m->FindVar("$WEIGHTS",&ok,false);
        return ok;
    }
    void OnBind(void *data) override {
        a->SetTextureValue(static_cast<ITexture*>(data));
        b->SetTextureValue(static_cast<ITexture*>(data));
        weights->SetVecValue(1.f,0.f,0.f,0.f);
    }
    void Release() override {delete this;}
    IMaterial *GetMaterial() override {return material;}
};
#include "lights.h"
#include "models.h"
#include "effects.inl"
#ifdef SFM_QT_EDITOR
#include "game_particles.inl"
#include "game_sound.inl"
#endif

// Native batch-mode tool host. Keep all DMX pointers inside the lifetime of a
// single evaluation. The map is requested outside the initialization callback.
namespace {
template<class... Args> void Log(const char* fmt,Args... args) {
    if (auto f=fopen("sfm-movie.log","a")) {
        fprintf(f,fmt,args...); fputc('\n',f); fclose(f);
    }
}
struct MovieTool final : public IToolSystem {
    IEngineTool *engine=nullptr;
    CreateInterfaceFn factory=nullptr,client=nullptr,server=nullptr;
    SfmMovieFrame sample{};
    IClientTools* tools=nullptr;
    MovieEffects effects;
    const char *sceneFailure=nullptr;
    void ClearScene() {
        effects.clear();
        if(tools) {
            ClearMovieModels(tools);
            ClearMovieLights(tools);
            tools=nullptr;
        }
    }
#ifdef SFM_QT_EDITOR
    const MovieLightOverride *DraftLight(MovieLightOverride &out,bool offline) const {
        if (offline || qtRequest.exporting || qtRequest.rebuildingThumbnail || qtRequest.edgeClip || qtRequest.draftLight<0) return nullptr;
        const auto &p=qtRequest.draftPose;
        out={qtRequest.draftLight,p.x,p.y,p.z,p.pitch,p.yaw,p.roll,p.fov,qtRequest.draftFovDelta};
        return &out;
    }
#endif
    bool EnsureTools() {
        if(tools)return true;
        if(auto cv=g_pCVar->FindVar("r_flashlightbrightness")){
            Log("Flashlight default %g",cv->GetFloat());
            if(CommandLine()->FindParm("-sfm_test_brightness"))cv->SetValue(CommandLine()->ParmValue("-sfm_test_brightness",cv->GetFloat()));
        }
        if(!client)engine->GetClientFactory(client);
        if(!client || !InitMovieModels(factory,client)){sceneFailure="model interfaces unavailable";return false;}
        tools=static_cast<IClientTools*>(client(VCLIENTTOOLS_INTERFACE_VERSION,nullptr));
        if(!tools)sceneFailure="client tool interface unavailable";
        return tools!=nullptr;
    }
    bool ApplyScene(bool defer=false,bool offline=false,bool skipPoseAndLights=false) {
        sceneFailure=nullptr;
        if(!EnsureTools())return false;
        auto frame=sample;
#ifdef SFM_QT_EDITOR
        FilterToolObjects(frame);
#endif
        if(!skipPoseAndLights){
#ifdef SFM_QT_EDITOR
            RenderProfile::Scope timer(RenderProfile::Models,qtRequest.exporting);
#endif
            if(!ApplyMovieModels(tools,frame)){sceneFailure="model registration or pose failed";return false;}
        }
        if(effects.last!=frame.frame && (frame.particleCount || frame.eventCount))
            Log("Effects frame %d particles %d events %d models %d",frame.frame,frame.particleCount,frame.eventCount,frame.modelCount);
        {
#ifdef SFM_QT_EDITOR
            RenderProfile::Scope timer(RenderProfile::Effects,qtRequest.exporting);
#endif
#ifdef SFM_QT_EDITOR
            const bool scrubbing=!offline && qtRequest.scrubbing && !qtRequest.exporting;
            if(scrubbing)scrubRendered=GetTickCount64();
#else
            const bool scrubbing=false;
#endif
            FilmLightingClock lighting(frame.globalTicks);
            if(!effects.apply(client,tools,frame,defer,offline,scrubbing)){sceneFailure="particle playback interface unavailable";return false;}
#ifdef SFM_QT_EDITOR
            // Preview Sound Clips (L) temp entities, queued by QtPreviewTempEnts.
            // An edge-trim or thumbnail request samples another clock: wait.
            if(!offline && !qtRequest.exporting && !qtRequest.edgeClip && !qtRequest.rebuildingThumbnail &&
               !previewTempEnts.empty()){
                for(auto h:previewTempEnts)
                    if(auto dag=CastElement<CDmeDag>(g_pDataModel->GetElement(h)))ReplayTemp(tools,dag);
                previewTempEnts.clear();
            }
#endif
        }
        if(!skipPoseAndLights){
#ifdef SFM_QT_EDITOR
            RenderProfile::Scope timer(RenderProfile::Lights,qtRequest.exporting);
#endif
#ifdef SFM_QT_EDITOR
            MovieLightOverride draft{};
            auto overrideLight=DraftLight(draft,offline);
#else
            const MovieLightOverride *overrideLight=nullptr;
#endif
            if(!ApplyMovieLights(tools,frame,offline,0,1,0.f,0.f,overrideLight)){sceneFailure="projected light registration failed";return false;}
        }
        return true;
    }
    IMaterialSystem *materials=nullptr;
    const char *output=nullptr;
    int endFrame=0;
    // -sfm_layoffshotlist: sorted, merged [begin,end) frame spans.
    std::vector<std::pair<int,int>> layoffSpans;
    static void AutolayoffError(const char *message){
        // Every caller is the -sfm_autolayoff batch path, which runs
        // unattended (capture.py, ifm, probes): a modal box here would block
        // the launcher forever, so the console warning is the only report.
        MovieWarning("[SFM autolayoff] Autolayoff Error: %s",message);
    }
    int NextLayoffFrame(int next) const {
        if(layoffSpans.empty())return next;
        for(const auto &span:layoffSpans)if(next<span.second)return next>span.first?next:span.first;
        return endFrame;
    }
    // Precedence: shot list > shot range > frame range > whole movie.
    // Frames are zero-based from film start; end frames are exclusive.
    bool ResolveLayoffRange(int &first,int &stop){
        auto cmd=CommandLine();
        SfmMovieFrame head{};
        if(!SfmMovieEvaluate(0,&head) || !head.film || !(head.fps>0)){AutolayoffError("Invalid autolayoff parameters");return false;}
        CDmeFilmClip *film=head.film;
        CDmeTrack *track=film->GetFilmTrack();
        auto toFrame=[&](DmeTime_t childTime){
            const double ticks=double((film->FromChildMediaTime(childTime,false)-film->GetStartTime()).GetTenthsOfMS());
            return int(std::llround(ticks*head.fps/10000.0));
        };
        auto split=[](const char *text){
            std::vector<std::string> names;std::string item;
            for(const char *p=text;;++p){
                if(!*p || *p==','){names.push_back(item);item.clear();if(!*p)break;}
                else item+=*p;
            }
            return names;
        };
        char message[1024];
        first=INT_MAX;stop=INT_MIN;
        if(const char *list=cmd->ParmValue("-sfm_layoffshotlist",(const char*)nullptr)){
            for(const auto &name:split(list)){
                CDmeClip *clip=track && !name.empty()?track->FindNamedClip(name.c_str()):nullptr;
                if(!clip){Msg("Couldn't find shot named '%s'\n",name.c_str());continue;}
                const int a=toFrame(clip->GetStartTime()),b=toFrame(clip->GetEndTime());
                if(b<=a)continue;
                layoffSpans.emplace_back(a,b);
                first=a<first?a:first;stop=b>stop?b:stop;
            }
            if(first>stop || layoffSpans.empty()){
                _snprintf_s(message,sizeof message,_TRUNCATE,"Unable to find any shots in shot list '%s'",list);
                AutolayoffError(message);return false;
            }
            std::sort(layoffSpans.begin(),layoffSpans.end());
            std::vector<std::pair<int,int>> merged;
            for(const auto &span:layoffSpans){
                if(!merged.empty() && span.first<=merged.back().second)
                    merged.back().second=span.second>merged.back().second?span.second:merged.back().second;
                else merged.push_back(span);
            }
            layoffSpans.swap(merged);
        }else if(const char *range=cmd->ParmValue("-sfm_layoffshotrange",(const char*)nullptr)){
            auto names=split(range);
            if(names.size()!=2){
                _snprintf_s(message,sizeof message,_TRUNCATE,"Invalid number of shots in shot range '%s' (expected 2)",range);
                AutolayoffError(message);return false;
            }
            CDmeClip *a=track?track->FindNamedClip(names[0].c_str()):nullptr;
            CDmeClip *b=track?track->FindNamedClip(names[1].c_str()):nullptr;
            if(!a || !b){
                _snprintf_s(message,sizeof message,_TRUNCATE,"Unable to find both shots in shot range '%s'",range);
                AutolayoffError(message);return false;
            }
            first=toFrame(a->GetStartTime());stop=toFrame(b->GetEndTime());
        }else if(const char *frames=cmd->ParmValue("-sfm_layoffframerange",(const char*)nullptr)){
            if(sscanf(frames,"%d,%d",&first,&stop)!=2){
                _snprintf_s(message,sizeof message,_TRUNCATE,"Unable to read both frames in frame range '%s'",frames);
                AutolayoffError(message);return false;
            }
        }else{
            first=0;stop=head.frameCount;
        }
        if(first<0 || first>=stop || stop>head.frameCount){
            layoffSpans.clear();AutolayoffError("Invalid autolayoff parameters");return false;
        }
        return true;
    }
    bool submitting=false;
    CDmeFilmClip *prepared=nullptr,*litShot=nullptr;
    int settle=0;
    bool settlingView=false;
#ifdef SFM_QT_EDITOR
    // Keep the engine's startup graphic on screen (gl_shader.cpp) until the editor window is up.
    static void HoldStartupScreen(bool hold){
        HMODULE module=GetModuleHandleW(L"engine.dll");
        if(auto set=module?reinterpret_cast<void(__cdecl *)(bool)>(GetProcAddress(module,"SfmHoldStartupScreen")):nullptr)set(hold);
    }
#endif
    void StopExport(const char* reason) {
        Log("Frame %d %s",sample.frame,reason);
        output=nullptr;
        engine->Command("quit\n");
    }
    char map[MAX_PATH]{};
    std::string previousMap;
    const char *mapOperation="startup",*mapPhase="waiting for level init";
    float mapCheckedAt=0,mapIdle=0;
    bool mapWaiting=false;
    bool loaded=false, pending=false, active=false, fullscreen=false, gameInput=false,ready=false;
    const char* GetToolName() override {return "Source Filmmaker";}
    bool Init() override {
        if (!engine || !factory) return false;
        if (loaded) return true;
#ifdef SFM_EDITOR_HOST
        if (!SfmEnsureFrontendLoaded(reinterpret_cast<void*>(factory), static_cast<void*>(engine))) {
            MovieWarning("[SFM startup] failed to load editor frontend DLL");
            return false;
        }
#endif
#ifdef SFM_QT_EDITOR
        StartExportHelpers();
#endif
        auto cmd=CommandLine();
        const char* path=cmd->ParmValue("-sfm_loadsession","");
        MovieAssetWarnings().clear();
        bool home=false;
#ifdef SFM_QT_EDITOR
        home=!*path && cmd->FindParm("-sfm_home") && !cmd->FindParm("-sfm_autolayoff");
#endif
        if ((!*path && !home) || !SfmMovieInit(factory)) {
            MovieWarning("[SFM startup] session '%s': %s",path,(*path || home)?"DMX initialization failed":"no session supplied");
            return false;
        }
        loaded=true;
#ifdef SFM_QT_EDITOR
        qtClosing=false;
        qtMapless=home;
        if(home){
            map[0]=0;output=nullptr;qtHomeFrame=-1;
            InitQtFilmResolve();
            HoldStartupScreen(true);
            Log("[SFM startup] waiting for session choice before loading a map");
            return true;
        }
        bool opened=QtOpenEditable(path,map,sizeof map,SfmMovieOpen);
        const char *openError=*QtSessionOpenError()?QtSessionOpenError():SfmMovieOpenError();
#else
        bool opened=SfmMovieOpen(path,map,sizeof map);
        const char *openError=SfmMovieOpenError();
#endif
        if (!opened) { MovieWarning("[SFM startup] cannot open session '%s': %s",path,openError); Shutdown();return false; }
        int frame=cmd->ParmValue("-sfm_frame",0);
        output=cmd->ParmValue("-sfm_autolayoff","");
        if (!*output)output=nullptr;
        layoffSpans.clear();
        if (output) {
            materials=static_cast<IMaterialSystem*>(factory(MATERIAL_SYSTEM_INTERFACE_VERSION,nullptr));
            if(!materials || !ResolveLayoffRange(frame,endFrame)) { Shutdown();return false; }
        }
        if (!SfmMovieEvaluate(frame,&sample)) { MovieWarning("[SFM startup] session '%s': frame %d could not be evaluated",path,frame);Shutdown();return false; }
        if(IsBlackMovieFrame(sample))sample.camera=nullptr;
#ifdef SFM_QT_EDITOR
        // Autolayoff bypasses QtRender/QtSession, so resolve render settings on load here.
        if(output)ResolveRenderSettings(RenderSettings(sample.root));
#endif
        Log("Opened %s map=%s frame=%d/%d fps=%g models=%d lights=%d",path,map,frame,sample.frameCount,sample.fps,sample.modelCount,sample.lightCount);
#ifdef SFM_QT_EDITOR
        if (MovieMapName(map) && !engine->IsMapValid(map))
            QtCacheSourceMap(map);
#endif
        if (!*map || !engine->IsMapValid(map)) {MovieWarning("[SFM startup] session '%s' requires unavailable map '%s'",path,map); Shutdown();return false;}
        if(output && endFrame>sample.frameCount){ AutolayoffError("Invalid autolayoff parameters");Shutdown();return false; }
#ifdef SFM_QT_EDITOR
        InitQtFilmResolve();
        if(!output)HoldStartupScreen(true);
#endif
        pending=true;
        return true;
    }
    void Shutdown() override {
        ShutdownMovieWorkers();
#ifdef SFM_QT_EDITOR
        exportTeam.reset();
        HoldStartupScreen(false);
        EndShutterGroup(false);
        RenderProfile::GpuSample::stop();
        RenderProfile::flush();
        if(qtActive){
            Log("[SFM scheduling] skipped hidden world views=%u delayed color frames=%u",skippedWorldViews,delayedColorFrames);
            skippedWorldViews=delayedColorFrames=0;
        }
        LeaveGameView();
        RestoreMovieLighting();
        RestoreDemoRate();
        canvas.reset();
        views.release();
        filmResolve.release();
        if(qtActive){movieConsole.stop();if(g_sfmFrontendApi.QtStop)QtStop();qtActive=false;}
        qtMapEngine=nullptr;qtDemoClient=nullptr;demoPhase=DemoIdle;
        qtMapless=false;qtHomeFrame=-1;
#endif
        ClearScene();
        ready=pending=mapWaiting=false; sample={};
        if (loaded) { SfmMovieShutdown();loaded=false; }
    }
    bool ServerInit(CreateInterfaceFn f) override {server=f;return f!=nullptr;}
    bool ClientInit(CreateInterfaceFn f) override {client=f;return f!=nullptr;}
    void ServerShutdown() override {server=nullptr;}
    void ClientShutdown() override {
#ifdef SFM_QT_EDITOR
        LeaveGameView();
        RestoreMovieLighting();
#endif
        ClearScene();client=nullptr;
    }
    bool CanQuit(const char*) override {return true;}
    void PostToolMessage(HTOOLHANDLE handle,KeyValues *message) override {
#ifdef SFM_QT_EDITOR
        if(message && !handle){
            if(!_stricmp(message->GetName(),"LevelLoadingHeartbeat")){
                if(qtActive)QtLoadHeartbeat(message->GetInt("progress",-1));
                return;
            }
            bool start=!_stricmp(message->GetName(),"StartSound");
            if(start || !_stricmp(message->GetName(),"StopSound")){
                if(recording)soundCapture.receive(engine,message,start);
                return;
            }
        }
        if(recording){
            if(handle)entityCapture.receive(handle,message,recordClock.next);
            if(liveGame && (record.entities&GameRecordSettings::Effects) && message &&
               !_stricmp(message->GetName(),"TempEntity"))tempCapture.receive(message,engine->ClientTime());
        }
        if(!liveGame && handle && message && !_stricmp(message->GetName(),"created"))newGameEntities.push_back(handle);
#endif
    }
    void Think(bool) override {HostRunFrameBegin();}
    void ServerLevelInitPreEntity() override {}
    void ServerLevelInitPostEntity() override {}
    void ServerLevelShutdownPreEntity() override {}
    void ServerLevelShutdownPostEntity() override {}
    void ServerFrameUpdatePreEntityThink() override {}
    void ServerFrameUpdatePostEntityThink() override {}
    void ServerPreClientUpdate() override {}
    void ServerPreSetupVisibility() override {}
    const char* GetEntityData(const char* text) override {return text;}
    void* QueryInterface(const char*) override {return nullptr;}
    void ClientLevelInitPreEntity() override {
        ready=false;
        if(mapWaiting)mapPhase="waiting for client entities";
#ifdef SFM_QT_EDITOR
        appliedGameMask=-1;newGameEntities.clear();
        movieConsole.levelChanged();
#endif
    }
    void ClientLevelInitPostEntity() override {
        ready=true;
#ifdef SFM_QT_EDITOR
        if(qtActive)QtMapLoaded(true);
        // A level can also arrive after the wait below gave up on it, or from
        // the console after Unload Map. The session has to be drawn again.
        if(qtMapless && !qtPath.empty()){
            qtMapless=false;presented=revision=clipRevision=-1;
        }
#endif
        const char *actual=engine->GetCurrentMap();
        Log("Client map initialized: requested '%s', actual '%s'",map,actual?actual:"");
        mapWaiting=false;
    }
    void ClientLevelShutdownPreEntity() override {
#ifdef SFM_QT_EDITOR
        LeaveGameView(demoPhase==DemoCapturing);
        RestoreMovieLighting();
#endif
        ClearScene();ready=false;
    }
    void ClientLevelShutdownPostEntity() override {}
    void ClientPreRender() override {}
    void ClientPostRender() override {}
    bool liveGame=false;
#ifdef SFM_QT_EDITOR
    enum { DemoIdle, DemoLoading, DemoCapturing, DemoReturn, DemoRestoring } demoPhase=DemoIdle;
    float demoStarted=0;
    bool demoKeep=false,demoRateSet=false;
    float demoPreviousRate=0;
    void RestoreDemoRate(){
        if(demoRateSet)if(auto cv=g_pCVar->FindVar("host_framerate"))cv->SetValue(demoPreviousRate);
        demoRateSet=false;
    }
#endif
    bool SetupEngineView(Vector &origin,QAngle &angles,float &fov) override {
#ifdef SFM_QT_EDITOR
        if(liveGame){
            // Preview the combined camera when only some channels are
            // armed. The other channels follow the evaluated movie shot.
            if(!recording || record.playerView)return false;
            auto base=recordSource;
            if(!record.append && sample.camera){
                matrix3x4_t view;Vector pos;QAngle rot;
                sample.camera->GetAbsTransform(view);MatrixAngles(view,rot,pos);
                base={pos.x,pos.y,pos.z,rot.x,rot.y,rot.z,sample.camera->GetFOVx(),0};
            }
            if(!(record.parts&GameRecordSettings::Position))origin.Init(base.x,base.y,base.z);
            if(!(record.parts&GameRecordSettings::Rotation))angles.Init(base.pitch,base.yaw,base.roll);
            if(!(record.parts&GameRecordSettings::Fov))fov=base.fov;
            return true;
        }
        if(demoPhase==DemoLoading)return false;
#else
        if(liveGame)return false;
#endif
        if (!ready || !sample.camera) return false;
        matrix3x4_t view;
        sample.camera->GetAbsTransform(view);
        MatrixAngles(view,angles,origin);
        fov=sample.camera->GetFOVx();
#ifdef SFM_QT_EDITOR
        if(qtActive && qtRequest.useWork){
            const auto &cam=qtRequest.work;
            origin.Init(cam.x,cam.y,cam.z);
            angles.Init(cam.pitch,cam.yaw,cam.roll);
            fov=cam.fov;
        }
#endif
        return true;
    }
    bool SetupAudioState(AudioState_t&) override {return false;}
    bool ShouldGameRenderView() override {
#ifdef SFM_EDITOR_HOST
        if (g_sfmFrontendApi.WantsGameRenderView) {
            return g_sfmFrontendApi.WantsGameRenderView() || liveGame || recording || settlingView || pending || mapWaiting;
        }
#endif
#ifdef SFM_QT_EDITOR
        // Keep VGUI, frame notifications and the shot warmup passes.
        if((capturedForExport || qtActive) && !settlingView && !liveGame && ready && !pending && !mapWaiting &&
           !recording && demoPhase==DemoIdle && !qtClosing){
            auto hwnd=static_cast<HWND>(engine->GetEngineHwnd());
            if(hwnd && IsWindow(hwnd) && !IsWindowVisible(hwnd) &&
               !CommandLine()->FindParm("-sfm_keep_game_view")){
                // The console notification painter also asks this question.
                if(!countedView){++skippedWorldViews;countedView=true;}
                return false;
            }
        }
#else
        if(output && !settlingView && !liveGame && ready && !pending && !mapWaiting &&
           !CommandLine()->FindParm("-sfm_keep_game_view")){
            return false;
        }
#endif
        return true;
    }
    bool IsThirdPersonCamera() override {return !liveGame && ready && sample.camera;}
    bool ShouldGamePlaySounds() override {return liveGame;}
    bool IsToolRecording() override {
#ifdef SFM_QT_EDITOR
        return recording;
#else
        return false;
#endif
    }
    IMaterialProxy *LookupProxy(const char* name) override {
        if(name && (!_stricmp(name,"sfm_blt_IMaterialProxy003") || !_stricmp(name,"sfm_blt")))return new MovieBlit;
        return nullptr;
    }
    void OnToolActivate() override {active=true;}
    void OnToolDeactivate() override {active=false;}
    bool TrapKey(ButtonCode_t key,bool down) override {
#ifdef SFM_QT_EDITOR
        if(liveGame && waitingForTake && key==KEY_F8){
            if(down)startTakeKey=true;
            return true;
        }
        if(liveGame && (key==KEY_F11 || key==KEY_ESCAPE)){
            if(down)leaveRequested=true;
            return true;
        }
#endif
        return false;
    }
    bool GetSoundSpatialization(int,int,SpatializationInfo_t&) override {return false;}
#ifdef SFM_QT_EDITOR
    bool qtActive=false,qtClosing=false,qtMapless=false;
    int qtHomeFrame=-1;
    int qtLostFrame=-1,qtLostFrames=0;
    float qtLostAt=0;
    // The level ended without the editor asking for it, such as a failed
    // changelevel or 'disconnect'. A normal change of level only takes a
    // few frames without a connection, so wait a little.
    bool QtLevelLost(){
        if(!qtActive || qtMapless || qtClosing || pending || mapWaiting ||
           (demoPhase!=DemoIdle && demoPhase!=DemoRestoring) || engine->IsInGame() || qtDemoClient->IsConnected()){
            qtLostFrames=0;
            return false;
        }
        const int frame=engine->HostFrameCount();
        if(frame==qtLostFrame)return false;
        qtLostFrame=frame;
        if(!qtLostFrames++)qtLostAt=engine->GetRealTime();
        return qtLostFrames>30 && engine->GetRealTime()-qtLostAt>1.f;
    }
    void InitQtFilmResolve(){
        materials=static_cast<IMaterialSystem*>(factory(MATERIAL_SYSTEM_INTERFACE_VERSION,nullptr));
        bool gpu=filmResolve.init(materials);
        QtRenderCapabilities(gpu,filmResolve.aoReady);
        Log("Film resolve %s %dx%d AO=%d",gpu?"GPU":"CPU",filmResolve.width,filmResolve.height,filmResolve.aoReady);
    }
    unsigned skippedWorldViews=0;
    bool countedView=false;
    // Own only the transition from serial to automatic during live play.
    ConVar *gameThreadMode=nullptr;
    void EndGameOverlap(){
        if(!gameThreadMode)return;
        if(gameThreadMode->GetInt()==1)gameThreadMode->SetValue(0);
        gameThreadMode=nullptr;
        Log("[SFM game] server overlap released");
    }
#include "draw_masks.inl"
    bool movieFullbright=false;
    int savedFullbright=0;
    void SetMovieFullbright(bool force){
        if(force==movieFullbright || !g_pCVar)return;
        auto fullbright=g_pCVar->FindVar("mat_fullbright");
        if(!fullbright)return;
        if(force)savedFullbright=fullbright->GetInt();
        movieFullbright=force;
        fullbright->SetValue(force?1:savedFullbright);
        // Tool rendering runs before the engine applies its per-frame
        // material configuration. Apply this change to the upcoming view.
        if(materials)materials->UpdateConfig(false);
    }
    void RestoreMovieLighting(){SetMovieFullbright(false);}
    int presented=-1,revision=-1,clipRevision=-1;
    // When the last scrub render applied particles. Scrub particles are a
    // shortened approximation; once the playhead rests, render them again.
    ULONGLONG scrubRendered=0;
    std::string qtPath;
    MovieWarnings renderWarnings;
    const char *renderFailure=nullptr;
    void ReportFrameFailure(int frame,const char *reason){
        if(qtRequest.rebuildingThumbnail){QtRenderError(reason);return;}
        const int shot=sample.shot?int(sample.shot->GetHandle()):-1;
        if(!qtRequest.exporting && !renderWarnings.first(shot,0,reason))return;
        char message[1024];
        _snprintf_s(message,sizeof message,_TRUNCATE,
            "frame %d, shot '%s', camera '%s', map '%s', tile %d/%d, eye %d, sample %d/%d: %s",
            frame,sample.shot?sample.shot->GetName():"",sample.camera?sample.camera->GetName():"",
            map,canvas.count?canvas.number+1:0,canvas.count,canvas.eye,
            refinement.total?MIN(refinement.index+1,refinement.total):0,refinement.total,reason);
        if(qtRequest.exporting)QtRenderError(message);
        else MovieWarning("[SFM preview] %s",message);
    }
    void CloseSession(){
        // RenderFrameBegin pumps Qt only while a map is ready. Leave the level
        // loaded and release every borrowed frame before unloading the DMX.
        EndShutterGroup(false);
        RestoreMovieLighting();ClearScene();prepared=nullptr;settle=0;
        movieConsole.sessionClosed();
        canvas.reset();views.release();refinement.reset();presented=revision=clipRevision=-1;
        qtRequest={};sample={};qtPath.clear();
        QtCloseSession();
        ResetOverlaySurfaces();rigHandles.clear();
        SfmMovieClose();
        MovieAssetWarnings().clear();renderWarnings.clear();
        Log("Closed session, kept map %s",map);
    }
    void SwitchSession(const char *path,const char *level,int target,const char *operation,const char *document){
        if(!QtValidMap(level)){
            MovieWarning("[SFM session] %s '%s', frame %d: map '%s' unavailable",
                operation,document,target,level);
            QtOpenError(qtPath.empty()?"That map is not mounted.":"That map is not mounted. The current session is still open.");return;
        }
        std::string next(path);
        if(auto current=QtCurrentPath())qtPath=current;
        char newMap[MAX_PATH]={};
        int oldFrame=sample.frame;
        EndShutterGroup(false);
        ClearScene();prepared=nullptr;
        sample={}; // opening a file frees the current document first
        movieConsole.sessionClosed();
        auto open=[&](const char *source,int frame,const char *fallbackMap)->std::string{
            if(!QtOpenEditable(source,newMap,sizeof(newMap),SfmMovieOpen))
                return *QtSessionOpenError()?QtSessionOpenError():SfmMovieOpenError();
            // The File > Open picker may have supplied a replacement for
            // an unavailable map. Keep that choice on a recovered reopen.
            if(!QtValidMap(newMap)){
                if(!QtValidMap(fallbackMap))return std::string("map unavailable: ")+newMap;
                strcpy_s(newMap,fallbackMap);
            }
            if(!SfmMovieEvaluate(frame,&sample))return "cannot evaluate the requested frame";
            CDisableUndoScopeGuard scope;
            sample.film->SetMapName(newMap);
            return {};
        };
        const auto error=open(next.c_str(),target,level);
        const bool failed=!error.empty();
        if(failed){
            if(qtPath.empty()){
                // A failed map check or evaluation can leave an opened DMX.
                // There is no previous session to reopen from the hub.
                sample={};SfmMovieClose();
                MovieWarning("[SFM session] open '%s' at frame %d: %s",next.c_str(),target,error.c_str());
                QtOpenError(error.c_str());return;
            }
            const auto restore=open(qtPath.c_str(),oldFrame,map);
            MovieWarning("[SFM session] %s '%s' (input '%s', frame %d, map '%s'): %s; rollback '%s' frame %d: %s",
                operation,document,next.c_str(),target,level,error.c_str(),qtPath.c_str(),oldFrame,
                restore.empty()?"restored":restore.c_str());
            if(!restore.empty()){
                // The error box runs an event loop. No view of the closed
                // document may exist while it is open.
                CloseSession();
                QtOpenError("Both sessions failed to load. Closing the editor.");
                qtClosing=true;engine->Command("quit\n");return;
            }
        }else qtPath=next;
        // A session opened after a disconnect needs a level load even when
        // its saved map name matches the previous session's desired map.
        MovieAssetWarnings().clear();renderWarnings.clear();
        QtSession(sample,qtPath.c_str(),newMap);
        // The shot under the head may name its own level: load that one
        // directly. QtRequestedMap is the movie's level otherwise.
        const char *wanted=QtRequestedMap();
        if(!wanted || !*wanted || !QtValidMap(wanted))wanted=newMap;
        const bool change=qtMapless || _stricmp(map,wanted)!=0;
        qtMapless=false;
        if(change){previousMap=map;mapOperation="session switch";}
        strcpy_s(map,wanted);
        presented=revision=clipRevision=-1;qtRequest={};refinement.reset();
        if(failed)QtOpenError("Could not load this session. The previous file was reopened.");
        if(change){ready=false;pending=true;}
        Log("Switched session %s map %s",qtPath.c_str(),map);
    }
    const char *RenderSample(SfmMovieFrame &at,int offset,bool newTime){
        const int frame=sample.frame;
        const char *failure=nullptr;
        if(refinement.steps>1 && newTime){
            RenderProfile::Scope timer(RenderProfile::Sample,qtRequest.exporting);
            QtTimeSample(true);
            {
                RenderProfile::Scope scene(RenderProfile::ShutterScene,qtRequest.exporting);
                if(!SfmMovieSample(frame,offset,sample.shot,&at) || !at.camera)failure="cannot evaluate shutter sample";
            }
            if(!failure){
                RenderProfile::Scope models(RenderProfile::ShutterModels,qtRequest.exporting);
                FilterToolObjects(at);
                if(!ApplyMovieModels(tools,at,false))failure="model registration failed during shutter sample";
            }
            if(!failure){
                RenderProfile::Scope particles(RenderProfile::ShutterEffects,qtRequest.exporting);
                FilmLightingClock lighting(at.globalTicks+offset);
                if(!effects.simulate(client,tools,at,qtRequest.exporting))failure="particle playback interface failed during shutter sample";
            }
            if(!failure && at.particleCount && (refinement.index==0 || refinement.index+1==refinement.total))
                Log("Shutter particles frame %d sample %d ticks %d systems %d",frame,refinement.index+1,at.shotTicks,int(effects.systems.size()));
            QtTimeSample(false);
        }
        if(refinement.steps==1)FilterToolObjects(at);
        // Light samples follow total refinement, independently of the
        // shutter step. Match the lens sample across tiles and stereo eyes.
        if(!failure){
            RenderProfile::Scope timer(RenderProfile::Lights,qtRequest.exporting);
            auto j=refinement.jitter(refinement.index);
            MovieLightOverride draft{};
            if(!ApplyMovieLights(tools,at,qtRequest.exporting,refinement.index,refinement.total,j.x,j.y,DraftLight(draft,false)))
                failure="projected light registration failed during refinement";
        }
        refinement.rendering=true;
        // Every image of the scene camera takes the same sample. Images at the
        // backbuffer size share one set of accumulation targets, so only the
        // first of those can refine.
        bool sharedTargets=false;
        for(int i=0;i<views.count && !failure;++i){
            const auto &pass=views.passes[i];
            if(pass.work || (!pass.film && sharedTargets))continue;
            if(!pass.film)sharedTargets=true;
            DrawPass(pass,[&]{return RenderMovieFrame(engine,materials,at,nullptr,&failure,offset);});
        }
        refinement.rendering=false;
        return failure;
    }
    // Points the request and the capture at one planned viewport image.
    template<class Draw> bool DrawPass(const ViewPass &pass,Draw draw){
        // Restore only these: drawing also updates the request, for example
        // when it completes a pending readback.
        const bool second=qtRequest.secondPass,work=qtRequest.useWork;
        const auto pose=qtRequest.work;
        qtRequest.secondPass=pass.second;qtRequest.useWork=pass.work;
        if(pass.second)qtRequest.work=qtRequest.secondaryPose;
        views.current=&pass;
        const bool ok=draw();
        views.current=nullptr;
        qtRequest.secondPass=second;qtRequest.useWork=work;qtRequest.work=pose;
        return ok;
    }
    // Keep the sampled pose inside an offline shutter group across frame
    // chunks, returning the data model to the playhead before finishing,
    // failing, canceling, or pumping an editor transition.
    bool shutterGroupActive=false,shutterPrepActive=false,shutterNeedsRestore=false;
    bool shutterHasSample=false,yieldExportChunk=false;
    int shutterFrame=-1,shutterLastOffset=0;
    SfmMovieFrame shutterAt{};
    void EndShutterGroup(bool restoreCenter,const char **failure=nullptr){
        if(shutterPrepActive){MoviePrepGroup(false);shutterPrepActive=false;}
        if(shutterGroupActive){SfmMovieGroup(false);shutterGroupActive=false;}
        if(restoreCenter && shutterNeedsRestore && shutterFrame>=0){
            RenderProfile::Scope restore(RenderProfile::Restore,qtRequest.exporting);
            SfmMovieFrame center{};
            if(SfmMovieEvaluate(shutterFrame,&center))sample=center;
            else if(failure && !*failure)*failure="cannot restore the center frame after shutter sampling";
        }
        shutterNeedsRestore=false;
        shutterHasSample=false;
        shutterFrame=-1;
        shutterLastOffset=0;
        shutterAt={};
    }
    void RefineView(){
        yieldExportChunk=false;
        if(!refinement.total){
            refinement.begin(sample);
            if(refinement.active())Log("Refine frame %d samples=%d shutter=%g steps=%d DOF=%d AA=%d",
                sample.frame,refinement.total,refinement.shutter,refinement.steps,refinement.dof,refinement.aa);
        }
        if(!refinement.active())return;
        const int frame=sample.frame;
        const char *failure=nullptr;
        const bool group=qtRequest.exporting && !qtRequest.poster && canvas.direct() &&
                         !CommandLine()->FindParm("-sfm_single_sample");
        const int limit=group?64:1;
        const bool cache=group && refinement.steps>1;
        static const bool cachedOperators=!CommandLine()->FindParm("-sfm_uncached_operators");
        static const bool prepareDraws=!CommandLine()->FindParm("-sfm_serial_prep");
        static const bool pruneChannels=!CommandLine()->FindParm("-sfm_unpruned_channels");
        if(shutterFrame!=frame || !shutterHasSample){
            shutterAt=sample;
            shutterFrame=frame;
            shutterLastOffset=0;
            shutterHasSample=false;
        }
        if(cache && !shutterGroupActive){
            SfmMovieGroup(true,cachedOperators);
            shutterGroupActive=true;
            const int lo=refinement.offsetForStep(0);
            const int hi=refinement.offsetForStep(refinement.steps-1);
            SfmMovieShutterWindow(MIN(lo,hi),MAX(lo,hi),pruneChannels);
        }
        if(cache && prepareDraws && !shutterPrepActive){
            MoviePrepGroup(true);
            shutterPrepActive=true;
        }
        if(refinement.steps>1)shutterNeedsRestore=true;
        LARGE_INTEGER chunkFreq{},chunkStart{};
        if(group){QueryPerformanceFrequency(&chunkFreq);QueryPerformanceCounter(&chunkStart);}
        for(int i=0;i<limit && refinement.active();++i){
            if(group && i>0 && (i&7)==0 && chunkFreq.QuadPart){
                LARGE_INTEGER now{};
                QueryPerformanceCounter(&now);
                const double elapsedMs=1000.0*double(now.QuadPart-chunkStart.QuadPart)/double(chunkFreq.QuadPart);
                if(elapsedMs>=80.0){
                    yieldExportChunk=true;
                    break;
                }
            }
            // Consecutive lens samples can share a shutter time. Retain
            // their pose and particle state, but jitter lights and lens anew.
            int offset=refinement.offset();
            const bool newTime=!shutterHasSample || shutterLastOffset!=offset;
            failure=RenderSample(shutterAt,offset,newTime);
            if(failure)break;
            shutterLastOffset=offset;
            shutterHasSample=true;
            ++refinement.index;
            if(canvas.advance)break;
        }
        if(group && !failure && refinement.active() && !canvas.advance)yieldExportChunk=true;
        const bool keepOpen=group && !failure && refinement.active() && !canvas.advance;
        if(!keepOpen)EndShutterGroup(refinement.steps>1,&failure);
        if(failure){
            ReportFrameFailure(frame,failure);
            refinement.index=refinement.total;
            return;
        }
    }
    bool FlipActive()const{
        if(!qtRequest.stereoFlip || qtRequest.exporting || !sample.camera || !views.showsScene())return false;
        auto settings=ProgressiveSettings(sample.root);
        return !settings || !settings->GetValue<bool>("on");
    }
    // An idle Stereo Flip redraw reuses the evaluated playhead pose.
    // Never advance simulation or replace the independent work view.
    bool DrawWithCameraModels(){
        renderFailure=nullptr;
        // Only the player viewpoint should show view models in place of
        // the local character. Restore the scene list for progressive passes.
        auto view=sample;
        if(view.camera && qtRequest.useWork && (DrawMask(false)&1))SfmMovieWorkModels(&view);
        bool change=view.models!=sample.models || view.modelCount!=sample.modelCount ||
                    view.sprites!=sample.sprites || view.spriteCount!=sample.spriteCount;
        if(change && !ApplyMovieModels(tools,view)){renderFailure="work camera model registration failed";return false;}
        bool ok=RenderMovieFrame(engine,materials,view,nullptr,&renderFailure);
        if(change && !ApplyMovieModels(tools,sample)){
            if(!renderFailure)renderFailure="cannot restore scene camera models";
            ok=false;
        }
        return ok;
    }
    // Query only on the requested freshly evaluated center frame. Shutter
    // samples and stereo flip redraws can leave different puppets active.
    void CollectFrustumObjects(){
        const int kind=qtRequest.frustumQuery;
        if(!kind || !sample.shot || !sample.camera || qtRequest.exporting)return;
        std::vector<FrustumObject> objects;
        int skipped=0;
        const int count=kind==1?sample.modelCount:sample.particleCount;
        for(int i=0;i<count;++i){
            CDmeDag *dag=kind==1?static_cast<CDmeDag*>(sample.models[i]):sample.particles[i];
            if(!dag || !dag->GetParent() || FindAnimationSetForDag(dag))continue;
            FrustumObject box{};
            bool available=kind==1?MovieModelBounds(int(dag->GetHandle()),box.mins,box.maxs):
                                   effects.particleBounds(dag,box.mins,box.maxs);
            if(!available){++skipped;continue;}
            static_assert(sizeof(box.guid)==sizeof(DmObjectId_t),"DMX GUID size");
            memcpy(box.guid,&dag->GetId(),sizeof(box.guid));
            objects.push_back(box);
        }
        QtFrustumResult(kind,int(sample.shot->GetHandle()),sample.frame,MAX(1.f,sample.camera->GetNearZ()),
                        sample.camera->GetFarZ(),objects.data(),int(objects.size()),skipped);
    }
    bool DrawViews(bool flipOnly=false){
        bool flip=FlipActive();
        qtRequest.previewEye=flip?(qtRequest.previewEye==1?2:1):0;
        for(int i=0;i<views.count;++i){
            const auto &pass=views.passes[i];
            if(flipOnly && pass.work)continue;
            if(!DrawPass(pass,[&]{return DrawWithCameraModels();})){
                ReportFrameFailure(qtRequest.frame,renderFailure?renderFailure:
                    pass.second?"secondary viewport render failed":"viewport render failed");
                return false;
            }
        }
        return true;
    }
    bool leaveRequested=false;
    using GameMouse=void(__cdecl *)(int);
    GameMouse clientMouse=nullptr,inputMouse=nullptr;
#include "game_record.inl"
    // -sfm_trace_hooks or SFM_TRACE_HOOKS=1: the Game Mode hooks of client.dll and server.dll
    // (sfm_game_mode_hooks.h) append their state to this log (tests/game_mode_hooks.py).
    static void ReportGameModeHooks(const char *when){
        static const bool trace=CommandLine()->FindParm("-sfm_trace_hooks") ||
            (getenv("SFM_TRACE_HOOKS") && atoi(getenv("SFM_TRACE_HOOKS")));
        if(!trace)return;
        using Report=void(__cdecl *)(const char*);
        for(const wchar_t *dll:{L"client.dll",L"server.dll"}){
            HMODULE module=GetModuleHandleW(dll);
            auto report=module?(Report)GetProcAddress(module,"SfmGameModeHooksReport"):nullptr;
            if(report)report(when);
            else Log("[SFM hooks] %s %ls unavailable",when,dll);
        }
        // How the engine's client started the sounds the server sent (cl_main.cpp).
        using SoundTrace=void(__cdecl *)(char*,int);
        HMODULE engineModule=GetModuleHandleW(L"engine.dll");
        auto soundTrace=engineModule?(SoundTrace)GetProcAddress(engineModule,"SfmEngineSoundTrace"):nullptr;
        char sounds[512]="";
        if(soundTrace)soundTrace(sounds,sizeof(sounds));
        Log("[SFM hooks] %s engine%s",when,soundTrace?sounds:" unavailable");
    }
    void LeaveGameView(bool keep=false){
        EndGameOverlap();
        if(!liveGame)return;
        ReportGameModeHooks("leave");
        if(waitingForTake){
            waitingForTake=false;
            QtGameStatus("Recording canceled before pre-roll.");
            Log("Game recording canceled before pre-roll");
        }
        StopGameCues();
        if(recording)soundCapture.finish(recordClock.sampleTime(0),keep && !recordError && recordClock.next>0);
        if(entityCapture.client){
            const char *activeMap=engine->GetCurrentMap();
            entityCapture.report(activeMap?activeMap:map,recordClock.next);
            Log("Game entity recording received=%d tracks=%d samples=%d invalid=%d tinted=%d tint=0x%06x",entityCapture.received,
                entityCapture.serial,entityCapture.written,entityCapture.invalid,entityCapture.tintSamples,entityCapture.lastTint);
            entityCapture.stop();
        }
        clientMouse(0);inputMouse(0);
        liveGame=gameInput=fullscreen=leaveRequested=false;
        effects.inGame=false;
        engine->OnModeChanged(false);
        engine->StopAllSounds();
        QtGameClose();
        // Invalidate all preview passes. A return to the same playhead still
        // needs a fully evaluated session camera, effects and draw list.
        EndShutterGroup(true);
        ClearScene();prepared=nullptr;settle=0;
        refinement.reset();presented=revision=clipRevision=-1;
        if(recording){
            recording=false;
            Log("Game camera frames=%d elapsed=%.3f append=%d keep=%d error=%s",recordClock.next,
                recordClock.elapsed,int(record.append),int(keep),recordError?recordError:"none");
            if(particleCapture.source)Log("Game particle samples=%d invalid=%d",particleCapture.samples,particleCapture.invalid);
            particleCapture.clear();tempCapture.clear();
            if(demoPhase==DemoCapturing){
                demoKeep=keep;demoPhase=DemoReturn;ready=false;
            }else QtRecordEnd(keep,recordError);
        }
        Log("Game mode ended, restoring movie frame %d",sample.frame);
    }
    bool GameCommandPending(){
        CameraPose pose={};bool setFov=true,draw=true;
        auto cmd=QtGameCommand(pose,setFov,draw,record);
        if(!cmd)return false;
        if(cmd==RecordGameCamera && record.demo[0]){
            RestoreMovieLighting();
            recordSource=pose;drawRecording=draw;
            demoPhase=DemoLoading;demoStarted=engine->GetRealTime();
            demoKeep=false;recordError=nullptr;
            EndShutterGroup(true);
            ClearScene();prepared=nullptr;settle=0;ready=false;
            refinement.reset();presented=revision=clipRevision=-1;
            // Otherwise sign-on and the first lightmap upload can advance
            // the demo clock by dozens of ticks before the first view.
            if(auto cv=g_pCVar->FindVar("host_framerate")){
                demoPreviousRate=cv->GetFloat();demoRateSet=true;
                cv->SetValue(float(record.fps>60?record.fps:60));
            }
            Log("Loading demo on %s",record.demoMap);
            engine->Command((std::string("playdemo \"")+record.demo+"\"\n").c_str());
            return true;
        }
        return StartGameView(cmd,pose,setFov,draw);
    }
    bool waitingForTake=false,startTakeKey=false,recordSetFov=false;
    // A take that cannot start says why in the status bar and in the log.
    static void RecordFailed(const char *why){QtGameStatus(why);Log("Game recording not started: %s",why);}
    bool BeginGameCapture(CameraPose pose,bool setFov,bool draw){
        {
            if((record.entities&GameRecordSettings::Particles) && !particleCapture.start(client)){
                RecordFailed("Particle capture needs a matching TF client. Update client.dll or uncheck Particle systems.");return false;
            }
            if(record.snap && !PositionGamePlayer(client,server,pose,setFov,false)){
                particleCapture.clear();RecordFailed("Could not teleport the player. Join the local game first.");return false;
            }
            recordSource=pose;recordError=nullptr;recording=true;drawRecording=draw;
            recordClock.begin(record.fps,record.lead,record.count,record.tail);
            // Let the operator line up against the first frame during pre-roll
            // even if the editor was paused in the middle of the shot.
            if(draw && !record.append && record.lead && sample.frame!=record.first){
                auto expected=sample.shot;
                effects.clear();
                if(!SfmMovieEvaluate(record.first,&sample) || !expected || sample.shot!=expected || !sample.camera){
                    recording=false;particleCapture.clear();ClearScene();prepared=nullptr;settle=0;
                    refinement.reset();presented=revision=clipRevision=-1;
                    RecordFailed("The first frame has no matching shot camera.");return false;
                }
                if(!ApplyScene()){ClearScene();drawRecording=false;}
            }
        }
        if(!entityCapture.start(client,factory,record.entities)){
            recording=false;particleCapture.clear();presented=revision=-1;
            RecordFailed("Cannot activate the game entity recorder. Check the local game is running.");return false;
        }
        if(!record.demo[0]){
            // Compare with the actual server player. noclip is a toggle.
            auto ct=client?static_cast<IClientTools*>(client(VCLIENTTOOLS_INTERFACE_VERSION,nullptr)):nullptr;
            auto st=server?static_cast<IServerTools*>(server(VSERVERTOOLS_INTERFACE_VERSION,nullptr)):nullptr;
            auto player=ct?static_cast<IClientEntity*>(ct->GetLocalPlayer()):nullptr;
            if(st && player && st->GetIServerEntity(player) && st->IsInNoClipMode(player)!=record.noclip)
                engine->Command("noclip\n");
            engine->Command(record.thirdPerson?"thirdperson\n":"firstperson\n");
            engine->Execute();
        }
        soundCapture.begin(record.sounds);
        preCue=postCue=-1;
        prePlayed=postPlayed=false;
        return true;
    }
    bool StartGameView(GameCommand cmd,CameraPose pose,bool setFov,bool draw){
        if(!client)engine->GetClientFactory(client);
        if(!server)engine->GetServerFactory(server);
        if(cmd==TeleportToView || cmd==ResetPlayer){
            bool ok=PositionGamePlayer(client,server,pose,setFov,cmd==ResetPlayer);
            QtGameStatus(!ok?"Player unavailable. Join the local game first.":
                cmd==ResetPlayer?"Player roll and FOV reset.":"Teleported the player to the viewport camera.");
            Log("Game player request %d result %d",cmd,int(ok));
            return false;
        }
        clientMouse=(GameMouse)GetProcAddress(GetModuleHandleW(L"client.dll"),"SfmGameMouse");
        inputMouse=(GameMouse)GetProcAddress(GetModuleHandleW(L"inputsystem.dll"),"SfmGameMouse");
        if(!clientMouse || !inputMouse || !QtGameOpen(engine->GetEngineHwnd())){
            QtGameClose();
            QtGameStatus("Could not activate Game Mode. Check the engine window and x64 client and inputsystem DLLs.");
            Log("Game mode unavailable client=%p input=%p hwnd=%p",clientMouse,inputMouse,engine->GetEngineHwnd());
            return false;
        }
        waitingForTake=cmd==RecordGameCamera && !record.demo[0] && record.waitForStart;
        startTakeKey=false;
        if(waitingForTake){
            recordSource=pose;drawRecording=draw;recordSetFov=setFov;
            QtGameStandby();
            Log("Game recording armed, waiting for F8");
        }else if(cmd==RecordGameCamera && !BeginGameCapture(pose,setFov,draw)){
            QtGameClose();return false;
        }
        EndShutterGroup(true);
        RestoreMovieLighting();
        // The game draws in its own window. Give it the viewports' memory.
        views.release();
        liveGame=gameInput=fullscreen=true;leaveRequested=false;
        effects.inGame=true;effects.releaseRate();UpdateGameVisibility();
        if(!draw)ClearScene();
        else if(sample.camera && ((DrawMask(false)&15)!=15 || !qtRequest.lightingEnabled))ApplyScene();
        engine->OnModeChanged(true);
        engine->Command("hideconsole\ngameui_hide\n");
        if(demoPhase!=DemoLoading){inputMouse(1);clientMouse(1);}
        if(!recording && !waitingForTake && demoPhase==DemoIdle && !qtRequest.exporting &&
           CommandLine()->FindParm("-sfm_threaded_game")){
            auto mode=g_pCVar->FindVar("host_thread_mode");
            if(mode && mode->GetInt()==0){
                mode->SetValue(1);
                if(mode->GetInt()==1)gameThreadMode=mode;
            }
            Log("[SFM game] automatic server overlap requested=%d",int(gameThreadMode!=nullptr));
        }
        Log("Game mode active on %s frame %d draw=%d",map,sample.frame,int(draw));
        ReportGameModeHooks("enter");
        return true;
    }
#include "export_segments.inl"
    void QtRender(){
        if(!qtActive){
            materials=static_cast<IMaterialSystem*>(factory(MATERIAL_SYSTEM_INTERFACE_VERSION,nullptr));
            qtPath=CommandLine()->ParmValue("-sfm_loadsession","");
            if(!client)engine->GetClientFactory(client);
            QtParticleCatalog(client?static_cast<IMovieParticleCatalog*>(client(SFM_PARTICLE_CATALOG,nullptr)):nullptr);
            QtParticleInstances(client?static_cast<IMovieParticleInstances*>(client(SFM_PARTICLE_INSTANCES,nullptr)):nullptr);
            QtParticleFactories(client?static_cast<IMovieParticleFactories*>(client(SFM_PARTICLE_FACTORIES,nullptr)):nullptr);
            qtMapEngine=engine;
            qtMapModelInfo=static_cast<IVModelInfoClient*>(factory(VMODELINFO_CLIENT_INTERFACE_VERSION,nullptr));
            qtDemoClient=static_cast<IVEngineClient*>(factory(VENGINE_CLIENT_INTERFACE_VERSION,nullptr));
            movieConsole.start(engine);
            if(qtMapless)QtStartHome();
            else QtSession(sample,qtPath.c_str(),map);
            qtActive=true;
            // The editor is up and has hidden the game window (or left it shown by option).
            HoldStartupScreen(false);
            auto shadowClip=g_pCVar->FindVar("r_threaded_shadow_clip");
            auto asyncMix=g_pCVar->FindVar("snd_mix_async");
            // Startup plus commands may be reset during map setup. Apply
            // once here so subsequent console changes remain authoritative.
            if(shadowClip)shadowClip->SetValue(CommandLine()->FindParm("-sfm_serial_shadow_clip")?0:1);
            if(asyncMix && CommandLine()->FindParm("-sfm_async_mix"))asyncMix->SetValue(1);
            Log("[SFM scheduling] r_threaded_shadow_clip=%d snd_mix_async=%d",
                shadowClip?shadowClip->GetInt():-1,asyncMix?asyncMix->GetInt():-1);
            if(qtMapless)Log("[SFM startup] Qt editor ready: home, no map or session");
            else Log("[SFM startup] Qt editor ready: session '%s', map '%s', frame %d",qtPath.c_str(),map,sample.frame);
        }
        if(qtClosing)return;
        // Home has no console panel. Wait for the first session before
        // sending the one-time signature through the Qt console queue.
        if(!qtMapless)movieConsole.printStartupSignature();
        movieConsole.drain();
        if(demoPhase==DemoLoading){
            if(!qtDemoClient->IsPlayingDemo())return;
            std::string level=engine->GetCurrentMap();
            std::replace(level.begin(),level.end(),'\\','/');
            if(!_strnicmp(level.c_str(),"maps/",5))level.erase(0,5);
            if(level.size()>4 && !_stricmp(level.c_str()+level.size()-4,".bsp"))level.resize(level.size()-4);
            if(_stricmp(level.c_str(),record.demoMap)){
                MovieWarning("[SFM demo] '%s': actual map '%s' differs from header '%s'; restoring '%s'",
                    record.demo,level.c_str(),record.demoMap,map);
                recordError="Demo map differs from the file header.";
                QtGameClose();ready=false;demoPhase=DemoReturn;
            }else if(StartGameView(RecordGameCamera,recordSource,true,drawRecording)){
                demoPhase=DemoCapturing;
            }else{
                ready=false;demoPhase=DemoReturn;
            }
            return;
        }
        if(demoPhase==DemoRestoring){
            if(qtDemoClient->IsPlayingDemo())return;
            Log("[SFM demo] '%s': restored movie map '%s'",record.demo,map);
            demoPhase=DemoIdle;
            QtRecordEnd(demoKeep,recordError);
        }
        if(liveGame){
            if(!leaveRequested && QtGamePump()){
                if(waitingForTake){
                    bool requested=QtGameStartRequested();
                    if(!requested && !startTakeKey)return;
                    waitingForTake=false;
                    if(!BeginGameCapture(recordSource,recordSetFov,drawRecording)){
                        LeaveGameView(false);return;
                    }
                    Log("Game recording started by F8");
                    return; // Feed the first pose after player commands take effect.
                }
                if(!recording || AdvanceGameTake())return;
            }
            // Let this frame's server job join before restoring the scene.
            if(gameThreadMode){EndGameOverlap();leaveRequested=true;return;}
            LeaveGameView(true);
            if(demoPhase==DemoReturn)return;
        }
        const bool wasEdge=qtRequest.edgeClip!=nullptr;
        QtRenderStatus(refinement.index,refinement.total);
        bool keepRunning;
        {
            RenderProfile::Scope pump(RenderProfile::Pump,RenderProfile::sampling);
            keepRunning=QtPump(qtRequest);
        }
        RenderProfile::sampling=RenderProfile::details() && qtRequest.exporting;
        if(!keepRunning){
            EndShutterGroup(true);
            RestoreMovieLighting();
            // Put shot convars back before Host_Shutdown writes config.cfg.
            movieConsole.sessionClosed();
            qtClosing=true;engine->Command("quit\n");return;
        }
        if(!qtPath.empty() && GameCommandPending())return;
        if(wasEdge!=(qtRequest.edgeClip!=nullptr)){
            EndShutterGroup(true);
            refinement.reset();presented=revision=-1;
            effects.clear();
        }
        const char *level=nullptr,*operation=nullptr,*document=nullptr;
        int target=0;
        if(const char *path=QtPendingSession(&level,&target,&operation,&document)){
            if(!*path)CloseSession();
            else SwitchSession(path,level,target,operation,document);
            return;
        }
        if(qtPath.empty())return;
        if(QtTakeMapUnload()){
            EndShutterGroup(true);
            RestoreMovieLighting();ClearScene();prepared=nullptr;settle=0;
            refinement.reset();presented=revision=clipRevision=-1;
            effects.clear();views.release();ready=false;pending=mapWaiting=false;
            qtMapless=true;qtHomeFrame=-1;
            QtMapUnloaded();
            engine->Command("disconnect\n");
            Log("[SFM map] unloaded '%s'; session map retained",map);
            return;
        }
        // A level switch needs fresh engine objects, but the movie,
        // channel bindings, playhead and Qt undo stack must stay alive.
        const char *requested=QtRequestedMap();
        // During an export only the editor's explicit request (the next
        // shot has its own level) switches, before that frame is rendered.
        const bool reload=QtTakeMapReload();
        if((!qtRequest.exporting || reload) && (_stricmp(map,requested) || (qtMapless && reload))){
            if(!QtValidMap(requested)){
                MovieWarning("[SFM map] load '%s' from '%s' at frame %d: map no longer mounted; current map retained",
                    requested,map,sample.frame);
                QtRestoreMap(map);
                QtMapLoaded(!qtMapless);
                QtOpenError("The requested map is no longer available. The current map was retained.");
                return;
            }
            EndShutterGroup(true);
            ClearScene();prepared=nullptr;settle=0;
            refinement.reset();presented=revision=clipRevision=-1;
            if(qtRequest.exporting)canvas.reset();
            previousMap=map;mapOperation="load map";
            strcpy_s(map,requested);
            CDisableUndoScopeGuard scope;
            // The movie keeps its own level while a shot's level is loaded.
            sample.film->SetMapName(QtSessionMap());
            qtMapless=false;ready=false;pending=true;
            return;
        }
        // A disconnected session still needs its Qt event pump, but cannot
        // render a world until a map is loaded again.
        if(qtMapless)return;
        if(qtRequest.exporting && qtRequest.exportPlan)PlanExport();
        if(qtRequest.exportHold)return;
        SetMovieFullbright(!qtRequest.lightingEnabled);
        UpdateGameVisibility();
        if(!qtRequest.exporting)effects.endReplay();
        if(!qtRequest.exporting && (canvas.count || canvas.planned))canvas.reset();
        if(!qtRequest.exporting || !sample.camera)EndShutterGroup(true);
        if(!qtRequest.exporting){segmentShown=0;replayNext=-1;}
        else if(qtRequest.exportSegment!=segmentShown && !StartSegment())return;
        int next=qtRequest.frame;
        // Rebuild scrub approximations once the playhead settles.
        if(next==presented && qtRequest.revision==revision && !qtRequest.scrubbing && !qtRequest.exporting &&
           !qtRequest.edgeClip && effects.coarse() && GetTickCount64()-scrubRendered>=300)
            presented=-1;
        // A viewport changed size or framing. Redraw the same movie frame.
        if(!qtRequest.exporting && views.stale(qtRequest))presented=-1;
        if(next==presented && qtRequest.revision==revision){
            // A level load the editor did not start (console map/changelevel)
            // leaves the frame presented: still run the film commands, model
            // preload and any deferred shot convars (cheap when unchanged).
            if(!qtRequest.edgeClip)movieConsole.shotChanged(sample.film,sample.shot);
            if(qtRequest.exporting && canvas.advance){
                EndShutterGroup(true);
                canvas.advance=false;
                refinement.begin(sample);
                if(refinement.active())RefineView();
                else if(!RenderMovieFrame(engine,materials,sample,nullptr,&renderFailure))
                    ReportFrameFailure(next,renderFailure?renderFailure:"cannot render the next export tile");
                return;
            }
            // The VGUI frontends switch cameras without a new revision.
            if(!qtRequest.exporting && !qtRequest.fitViews)views.plan(materials,qtRequest,sample.camera!=nullptr);
            if(FlipActive()){DrawViews(true);return;}
            if(qtRequest.refine && sample.camera && views.showsScene())RefineView();
            return;
        }
        EndShutterGroup(true);
        refinement.reset();
        // A proposed edge can extend beyond the old active interval. Both
        // channel playback and the overlay compositor need the proposed clock.
        // Restore it even while settling, on a failed render or on early exit.
        struct PreviewClock{
            CDmeClip *clip;
            DmeTime_t start,duration,offset;
            explicit PreviewClock(const EditorRequest &r):clip(static_cast<CDmeClip*>(r.previewElement)){
                if(!clip)return;
                CDisableUndoScopeGuard guard;
                start=clip->GetStartTime();duration=clip->GetDuration();offset=clip->GetTimeOffset();
                clip->SetStartTime(DmeTime_t(r.previewStart));
                clip->SetDuration(DmeTime_t(r.previewDuration));
                clip->SetTimeOffset(DmeTime_t(r.previewOffset));
            }
            ~PreviewClock(){
                if(!clip)return;
                CDisableUndoScopeGuard guard;
                clip->SetStartTime(start);clip->SetDuration(duration);clip->SetTimeOffset(offset);
            }
        } previewClock(qtRequest);
        // Capture the last applied center frame before any scrub rewind
        // clears the effect state, and avoid comparing across clip edits.
        const int previousEffectFrame=clipRevision==qtRequest.clipRevision && effects.last==sample.frame
            ? effects.last : -1;
        if(clipRevision!=qtRequest.clipRevision){effects.clear();clipRevision=qtRequest.clipRevision;}
        if(next!=sample.frame || qtRequest.revision!=revision){
            if(next<sample.frame || next-sample.frame>4)effects.clear();
            SfmMovieFrame evaluated{};
            RenderProfile::Scope timer(RenderProfile::Center,RenderProfile::sampling);
            const bool ok=qtRequest.edgeClip
                ? SfmMovieEdge(next,qtRequest.edgeClip,qtRequest.edgeGlobal,qtRequest.edgeMedia,&evaluated)
                : qtRequest.exporting?SfmMovieEvaluate(next,&evaluated)
                : SfmMoviePreview(next,previousEffectFrame,sample.shot,
                                  qtRequest.triggerEffectsInReverse || qtRequest.scrubbing,&evaluated);
            if(!ok){ReportFrameFailure(next,"movie evaluation failed");return;}
            sample=evaluated;
            if(IsBlackMovieFrame(sample))sample.camera=nullptr;
            if(!qtRequest.edgeClip && !qtRequest.exporting)
                QtPreviewCommands(next,static_cast<CDmeClip*>(sample.shot));
        }
        // Per-shot convars and commands (CMovieDoc::RunConCommands). A proposed
        // edge is a transient trim and keeps the current shot's settings.
        if(!qtRequest.edgeClip)movieConsole.shotChanged(sample.film,sample.shot);
        if(prepared!=sample.shot){
            ClearScene();prepared=sample.shot;settle=sample.camera?3:0;
        }
        // A transient trim must not rebind the shot, selection or gizmos.
        struct PreviewScope{
            bool active;
            explicit PreviewScope(bool enabled):active(enabled){if(active)QtTimeSample(true);}
            ~PreviewScope(){if(active)QtTimeSample(false);}
        } edgeScope(qtRequest.edgeClip!=nullptr);
        if(!qtRequest.edgeClip){
            RenderProfile::Scope timer(RenderProfile::Update,RenderProfile::sampling);
            QtUpdate(sample,qtRequest.exporting);
        }
        QtRefreshLens(qtRequest);
        // A still is a finished picture like an exported frame. Never return
        // its first sample on the way to the refined one.
        const bool still=!qtRequest.exporting && qtRequest.still && sample.camera &&
            !(qtRequest.stillSecondary?qtRequest.secondaryWork:qtRequest.useWork);
        if((qtRequest.exporting || still) && sample.camera)refinement.begin(sample);
        if(next==presented && revision!=qtRequest.revision && !effects.systems.empty())effects.rewind();
        const bool skipCenterPoseAndLights=qtRequest.exporting && sample.camera && tools!=nullptr &&
            settle==0 && refinement.active() && refinement.steps>1;
        const bool sceneApplied=!sample.camera || ApplyScene(refinement.steps>1,qtRequest.exporting,skipCenterPoseAndLights);
        // Preview Sound Clips temp ents are one-shot for this request: drop
        // any ApplyScene did not fire (no camera, export, failure). Edge-trim
        // and thumbnail requests leave them for the next preview request.
        if(!qtRequest.edgeClip && !qtRequest.rebuildingThumbnail)previewTempEnts.clear();
        if(!sceneApplied){
            ReportFrameFailure(next,sceneFailure?sceneFailure:"scene setup failed");return;
        }
        if(!qtRequest.edgeClip)QtAimWork(qtRequest);
        if(settle>0){--settle;settlingView=true;return;}
        // A shot of a movie must not depend on what this process drew before it.
        if(!qtRequest.exporting)litShot=nullptr;
        else if(sample.shot!=litShot){
            static auto forget=reinterpret_cast<void(*)()>(GetProcAddress(GetModuleHandleW(L"engine.dll"),"SFMForgetModelLight"));
            if(forget)forget();
            litShot=sample.shot;
        }
        if(qtRequest.exporting){
            RenderProfile::Scope timer(RenderProfile::Prepare,RenderProfile::sampling);
            // Give the viewports' memory to the export canvas.
            int width=0,height=0;
            materials->GetBackBufferDimensions(width,height);
            views.planExport(MAX(width,1),MAX(height,1));
            if(!canvas.begin(materials,qtRequest,sample.camera!=nullptr)){
                ReportFrameFailure(next,"cannot allocate or configure the export canvas");
                return;
            }
        }else views.plan(materials,qtRequest,sample.camera!=nullptr);
        if((qtRequest.exporting || still) && sample.camera){
            if(refinement.active()){
                Log("Refine export frame %d samples=%d shutter=%g steps=%d DOF=%d AA=%d",
                    next,refinement.total,refinement.shutter,refinement.steps,refinement.dof,refinement.aa);
                presented=next;revision=qtRequest.revision;
                RefineView();return;
            }
        }
        if(!DrawViews())return;
        presented=next;revision=qtRequest.revision;
        if(qtRequest.frustumQuery)CollectFrustumObjects();
    }
#endif
#ifdef SFM_QT_EDITOR
    // The engine sleeps before each frame while another application is
    // active. That would make an export in the background several times slower.
    int focusSleep=-1;
    void keepAwake(bool exporting){
        if(exporting==(focusSleep>=0))return;
        auto sleep=g_pCVar->FindVar("engine_no_focus_sleep");
        if(!sleep)return;
        const int before=exporting?max(sleep->GetInt(),0):-1;
        sleep->SetValue(exporting?0:focusSleep);
        focusSleep=before;
    }
#endif
    void RenderFrameBegin() override {
        settlingView=false;
#ifdef SFM_QT_EDITOR
        capturedForExport=countedView=false;
        if(qtMapless)return;
#endif
        if (submitting || !ready || !engine->IsInGame())return;
#ifdef SFM_QT_EDITOR
        if(!output){
            RenderProfile::ExportTick tick(qtRequest.exporting);
            submitting=true;
            QtRender();
            keepAwake(qtRequest.exporting);
            // Offline refinement can render several shutter samples before
            // the next engine tick. Keep batches bounded so Qt still pumps
            // events and can cancel between batches.
            if(qtRequest.exporting && !CommandLine()->FindParm("-sfm_single_sample")){
                const int frame=sample.frame;
                for(int n=0;n<63 && refinement.index%64!=0 && !yieldExportChunk && !qtClosing && qtRequest.exporting &&
                    sample.frame==frame && refinement.active() && !canvas.advance;++n)
                    QtRender();
            }
            submitting=false;return;
        }
#endif
        if (!output) {
            if (sample.camera && !tools && !ApplyScene())Log("Preview setup failed");
            return;
        }
        submitting=true;
        if (prepared!=sample.shot) {
            prepared=sample.shot;
            settle=sample.camera?3:0;
        }
        if (!sample.camera && tools) ClearScene();
        const char *captureFailure=nullptr;
        if (sample.camera && !ApplyScene(false,true)) StopExport(sceneFailure?sceneFailure:"scene setup failed");
        else if (settle>0) { --settle; settlingView=true; }
        else if (!RenderMovieFrame(engine,materials,sample,output,&captureFailure)) StopExport(captureFailure?captureFailure:"capture failed");
        else if(NextLayoffFrame(sample.frame+1)>=endFrame)StopExport("sequence complete");
        else if(!SfmMovieEvaluate(NextLayoffFrame(sample.frame+1),&sample))StopExport("evaluation failed");
        else if(IsBlackMovieFrame(sample))sample.camera=nullptr;
        submitting=false;
    }
    void RenderFrameEnd() override {
#ifdef SFM_QT_EDITOR
        capturedForExport=false;
#endif
    }
    void HostRunFrameBegin() override {
#ifdef SFM_QT_EDITOR
        // The normal render hook requires an in-game level. Until the first
        // successful open, service the home screen from the host thread.
        // Think can call this hook more than once in one host frame.
        if(qtMapless){
            if(submitting || qtClosing || !loaded)return;
            int frame=engine->HostFrameCount();
            if(qtHomeFrame==frame)return;
            qtHomeFrame=frame;
            submitting=true;QtRender();keepAwake(qtRequest.exporting);submitting=false;
            if(qtMapless || qtClosing)return;
            // SwitchSession has queued the initial map. Hand it to the same
            // pending-level path used by an explicit -sfm_loadsession.
        }
        if(demoPhase==DemoLoading){
            float elapsed=engine->GetRealTime()-demoStarted;
            if(elapsed>60 || (elapsed>2 && !qtDemoClient->IsPlayingDemo())){
                MovieWarning("[SFM demo] '%s': playback did not reach map '%s' after %.1f s; restoring '%s'",
                    record.demo,record.demoMap,elapsed,map);
                QtGameClose();recordError="Could not start demo playback. Check the console.";
                demoPhase=DemoReturn;
            }
        }
        if(demoPhase==DemoCapturing && !qtDemoClient->IsPlayingDemo())LeaveGameView(true);
        // Never reload a level inside the playback disconnect callback.
        // Apply the editable shot only once the original movie is live.
        if(demoPhase==DemoReturn){
            if(qtDemoClient->IsPlayingDemo())engine->Command("stopdemo\n");
            RestoreDemoRate();
            previousMap=record.demoMap;mapOperation="restore after demo";
            demoPhase=DemoRestoring;ready=false;pending=true;
        }
        if(QtLevelLost()){
            MovieWarning("[SFM map] '%s' ended at frame %d; the editor continues without a level",map,sample.frame);
            qtLostFrames=0;
            EndShutterGroup(true);refinement.reset();presented=revision=clipRevision=-1;
            if(qtRequest.exporting)QtRenderError("The map was closed during the export.");
            // No frame hook runs without a level: keep the editor alive as after Unload Map.
            qtMapless=true;qtHomeFrame=-1;
            QtMapUnloaded();
        }
#endif
        if(pending){
            pending=false;mapWaiting=true;mapIdle=0;mapCheckedAt=engine->GetRealTime();mapPhase="waiting for level init";
            Log("[SFM map] %s: loading '%s' from '%s' at frame %d",mapOperation,map,previousMap.c_str(),sample.frame);
            engine->ChangeToMap(map);
        }
        // A level loads inside a few engine frames that block until they are done,
        // for minutes on a cold disk. Only time spent in ordinary frames shows that
        // nothing is loading any more.
        if(mapWaiting){
            const float now=engine->GetRealTime();
            mapIdle+=MIN(now-mapCheckedAt,.5f);mapCheckedAt=now;
        }
        if(mapWaiting && mapIdle>=30.f){
            const char *actual=engine->GetCurrentMap();
            MovieWarning("[SFM map] %s: '%s' from '%s' is still %s after 30 idle s (current '%s', frame %d)",
                mapOperation,map,previousMap.c_str(),mapPhase,actual?actual:"",sample.frame);
            mapWaiting=false;
#ifdef SFM_QT_EDITOR
            // QtLevelLost() keeps the editor alive when the load failed
            HoldStartupScreen(false); // no editor is coming: let the engine show what it has
#endif
        }
    }
    void HostRunFrameEnd() override {}
    void VGui_PreRender(int mode) override {
#ifdef SFM_EDITOR_HOST
        if (g_sfmFrontendApi.OnVGuiPreRender) g_sfmFrontendApi.OnVGuiPreRender(mode);
#endif
    }
    void VGui_PostRender(int mode) override {
#ifdef SFM_EDITOR_HOST
        if (g_sfmFrontendApi.OnVGuiPostRender) g_sfmFrontendApi.OnVGuiPostRender(mode);
#endif
    }
    void VGui_PreSimulate() override {
#ifdef SFM_EDITOR_HOST
        if (g_sfmFrontendApi.OnVGuiPreSimulate) g_sfmFrontendApi.OnVGuiPreSimulate();
#endif
    }
    void VGui_PostSimulate() override {
#ifdef SFM_EDITOR_HOST
        if (g_sfmFrontendApi.OnVGuiPostSimulate) g_sfmFrontendApi.OnVGuiPostSimulate();
#endif
    }
    vgui::VPANEL GetClientWorkspaceArea() override {
#ifdef SFM_EDITOR_HOST
        return g_sfmFrontendApi.GetClientWorkspaceArea
                   ? static_cast<vgui::VPANEL>(g_sfmFrontendApi.GetClientWorkspaceArea())
                   : 0;
#else
        return 0;
#endif
    }
    void SFM_Unknown_ToolSlot46(bool input,bool full) override {gameInput=input;fullscreen=full;}
    bool SFM_Unknown_ToolSlot47() override {return fullscreen;}
    bool SFM_Unknown_ToolSlot48() override {return gameInput || !active;}
    void SFM_Unknown_ToolSlot49(bool full) override {fullscreen=full;}
    bool SFM_Unknown_ToolSlot50() override {return active;}
    bool SFM_Unknown_ToolSlot51() override {return output!=nullptr;}
};
struct Dictionary final:public IToolDictionary {
    MovieTool tool;
    bool created=false;
    bool Connect(CreateInterfaceFn f) override {
        tool.factory=f;
        tool.engine=static_cast<IEngineTool*>(f(VENGINETOOL_INTERFACE_VERSION,nullptr));
        Log("Engine tools %p",tool.engine);
        return tool.engine!=nullptr;
    }
    void Disconnect() override {Shutdown();tool.factory=nullptr;tool.engine=nullptr;}
    void* QueryInterface(const char *name) override {return tool.QueryInterface(name);}
    InitReturnVal_t Init() override {return tool.engine?INIT_OK:INIT_FAILED;}
    void Shutdown() override {tool.Shutdown();created=false;}
    void CreateTools() override {created=true;}
    int GetToolCount() const override {return created?1:0;}
    IToolSystem* GetTool(int i) override {return created&&i==0?&tool:nullptr;}
};
Dictionary dict;
}
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(Dictionary,IToolDictionary,VTOOLDICTIONARY_INTERFACE_VERSION,dict);

// Exercise the same frame evaluator before the game DLLs have initialized.
extern "C" __declspec(dllexport) int IFM_CheckSession(CreateInterfaceFn factory,const char* path) {
    if (!SfmMovieInit(factory)) return 2;
    struct End { ~End(){ SfmMovieShutdown(); } } end;
    char map[MAX_PATH]{};
    if (!SfmMovieOpen(path,map,sizeof map)) return 3;
    SfmMovieFrame frame{};
    if (!SfmMovieEvaluate(0,&frame)) return 4;
    printf("map %s, %d frames at %.3f fps\n",map,frame.frameCount,frame.fps);
    int cameraFrames=0;
    CDmeFilmClip* shot=nullptr;
    for(int i=0,n=frame.frameCount; i<n; ++i) {
        if(!SfmMovieEvaluate(i,&frame))return 5;
        if(IsBlackMovieFrame(frame)) {
            unsigned char pixels[128*72*3]={};
            if(!RenderMovieOverlay(frame,128,72,pixels))return 8;
            int peak=0;
            for(auto c:pixels)if(c>peak)peak=c;
            if(peak)printf("overlay %d peak %d\n",i,peak);
            continue;
        }
        if(!frame.camera){
            printf("frame %d shot '%s' has no scene camera\n",i,frame.shot->GetName());
            return 7;
        }
        matrix3x4_t m;
        frame.camera->GetAbsTransform(m);
        Vector pos;QAngle ang;
        MatrixAngles(m,ang,pos);
        float fov=frame.camera->GetFOVx();
        if(!pos.IsValid() || !ang.IsValid() || !(fov>0 && fov<180))return 6;
        if(shot!=frame.shot) {
            printf("frame %d cameraspace FOV %.4f origin %.3f %.3f %.3f models %d lights %d channels %d\n",i,fov,pos.x,pos.y,pos.z,frame.modelCount,frame.lightCount,frame.playChannels);
            shot=frame.shot;
        }
        ++cameraFrames;
    }
    printf("%d camera frames\n",cameraFrames);
    return 0;
}
