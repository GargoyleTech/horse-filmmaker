#pragma once
#include <cstdio>
// Opt-in wall-clock timings for the Qt export thread. Nested scopes overlap;
// GPU work may complete later, especially in the synchronous readback scope.
#include <cstdlib>
#include "render_prep.h"

namespace RenderProfile {
enum Kind { Frame, Models, Effects, Lights, Sample, View, Occlusion, Resolve, Readback, Canvas,
    ShutterScene, ShutterModels, ShutterEffects, Restore, NormalView,
    Host, BetweenTicks, ThreadCpu, ProcessCpu, Pump, Center, Update, Prepare, Channels, Graph, Operate, Walk,
    PoseInputs, PoseWork, PoseWait, PosePublish, BoneSample, FaceSample, MaterialSample, PoseJobs, PoseBones, WorkerJobs, GraphHits, GraphBuilds, Operators,
    GpuAO, GpuView, GpuResolve, GpuSubmitted, GpuDropped, GpuUnsupported, MaterialMissHits, SkippedChannels, Count };
static const char *const names[] = {"capture", "models", "effects", "lights", "shutter_evaluation",
    "render_view", "ambient_occlusion", "resolve", "pixel_readback", "canvas_and_output",
    "shutter_scene", "shutter_models", "shutter_effects", "restore_center", "normal_view",
    "export_tick","between_export_ticks","owner_cpu","process_cpu","qt_pump","center_evaluation","editor_update","canvas_begin",
    "channel_play","operator_plan","operator_execute","scene_visit",
    "pose_inputs","pose_dispatch_and_join","pose_join_wait","model_apply",
    "sample_skeleton","sample_face","sample_materials","pose_jobs","pose_bones","worker_pose_jobs",
    "operator_cache_hits","operator_graph_builds","operators_run",
    "gpu_sample_ao","gpu_sample_view","gpu_sample_resolve","gpu_submitted","gpu_dropped","gpu_unsupported",
    "prep_missing_material_hits","shutter_channels_skipped"};
static_assert(sizeof(names)/sizeof(names[0])==Count,"Missing profile label");
struct Counter { unsigned long long calls=0; double seconds=0; };
inline Counter counters[Count];
inline FilmPrep::Stats prep{};
inline bool enabled(){ static const bool on=std::getenv("SFM_RENDER_PROFILE")!=nullptr; return on; }
inline bool details(){static const bool on=enabled() && std::getenv("SFM_RENDER_DETAIL");return on;}
inline bool sampling=false;
inline void add(Kind k,unsigned long long calls=1,double seconds=0.){
    auto &c=counters[k];c.calls+=calls;c.seconds+=seconds;
}
inline double elapsed(LARGE_INTEGER start,LARGE_INTEGER end){
    static const double seconds=[](){LARGE_INTEGER f;QueryPerformanceFrequency(&f);return 1./f.QuadPart;}();
    return double(end.QuadPart-start.QuadPart)*seconds;
}
inline void flush(){
    if(!enabled())return;
    const char *path=std::getenv("SFM_RENDER_PROFILE");
    if(!path || !*path)return;
    if(auto f=fopen(path,"w")){
        fputs("scope,calls,wall_seconds\n",f);
        for(int i=0;i<Count;++i)fprintf(f,"%s,%llu,%.6f\n",names[i],counters[i].calls,counters[i].seconds);
        if(details())for(int i=0;i<FilmPrep::Count;++i)
            fprintf(f,"%s,%llu,%.6f\n",FilmPrep::names[i],prep.calls[i],prep.seconds[i]);
        fclose(f);
    }
}
struct Scope {
    Kind kind; bool active;
    LARGE_INTEGER start{};
    Scope(Kind k,bool exportActive):kind(k),active(exportActive && enabled()){
        if(active)QueryPerformanceCounter(&start);
    }
    ~Scope(){
        if(!active)return;
        LARGE_INTEGER end;QueryPerformanceCounter(&end);
        add(kind,1,elapsed(start,end));
        if(kind==Frame && counters[Frame].calls%256==0)flush();
    }
};
// Only count gaps between consecutive active export ticks. Excludes idle
// editor time and first/last partial ticks at job boundaries.
struct ExportTick {
    bool &exporting;
    LARGE_INTEGER start{};
    inline static LARGE_INTEGER previous{};
    // Kernel + user CPU time includes work between host callbacks. Sample once
    // per tick so the OS accounting calls stay outside all per-bone loops.
    static void cpu(bool continuing){
        static ULONGLONG last[2]={};
        for(int i=0;i<2;++i){
            FILETIME created,exitTime,kernel,user;
            BOOL ok=i?GetProcessTimes(GetCurrentProcess(),&created,&exitTime,&kernel,&user):
                      GetThreadTimes(GetCurrentThread(),&created,&exitTime,&kernel,&user);
            if(!ok){last[i]=0;continue;}
            auto ticks=[](FILETIME t){return (ULONGLONG(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
            ULONGLONG now=ticks(kernel)+ticks(user);
            if(continuing && last[i] && now>=last[i])add(i?ProcessCpu:ThreadCpu,1,double(now-last[i])*1e-7);
            last[i]=now;
        }
    }
    explicit ExportTick(bool &active):exporting(active){
        if(!details())return;
        QueryPerformanceCounter(&start);
        if(active && previous.QuadPart)add(BetweenTicks,1,elapsed(previous,start));
        if(active)cpu(previous.QuadPart!=0);
        sampling=active;
    }
    ~ExportTick(){
        if(!details())return;
        LARGE_INTEGER end;QueryPerformanceCounter(&end);
        if(sampling || exporting)add(Host,1,elapsed(start,end));
        if(!exporting && previous.QuadPart)cpu(true);
        if(exporting && !previous.QuadPart)cpu(false);
        previous.QuadPart=exporting?end.QuadPart:0;
        sampling=false;
    }
};
}
