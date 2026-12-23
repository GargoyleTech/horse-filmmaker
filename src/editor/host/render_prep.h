#pragma once
// Plain data shared by the Qt host and TF client only during a synchronous
// offline view. Each row measures inclusive wall time, or counts items.
namespace FilmPrep {
#define SFM_PREP_ROWS(X) \
    X(View,client_view) X(Scene,client_scene) X(Visibility,setup_visibility) \
    X(ShadowDepth,shadow_depth) X(ShadowTextures,shadow_textures) X(Setup,world_setup) \
    X(WorldList,world_list) X(BuildBsp,bsp_build) X(Prune,prune_leaves) \
    X(Dirty,dirty_leaves) X(Entities,entity_setup) X(List,entity_list) X(Details,detail_list) \
    X(Gather,leaf_gather) X(Filter,leaf_filter) X(Bounds,entity_bounds) X(Cull,frustum_cull) \
    X(Alpha,entity_alpha) X(Occlusion,entity_occlusion) X(Publish,entity_publish) \
    X(WorldDraw,draw_world) X(Opaque,draw_opaque) X(Translucent,draw_translucent) \
    X(Brush,opaque_brush) X(Models,opaque_fast) X(Other,opaque_other) X(StaticProps,opaque_static) \
    X(Particles,opaque_particles) X(Compact,compact_lists) X(Submitted,submitted_entities) \
    X(Leaves,leaves) X(Raw,raw_entries) X(Candidates,candidates) X(Visible,survivors) \
    X(DirtyCount,dirty_count) X(Parallel,parallel_lists) X(WorkerItems,worker_items) X(Wait,join_wait)
#define SFM_PREP_ID(k,name) k,
enum Kind { SFM_PREP_ROWS(SFM_PREP_ID) Count };
#undef SFM_PREP_ID
#define SFM_PREP_NAME(k,name) "prep_" #name,
static const char *const names[] = { SFM_PREP_ROWS(SFM_PREP_NAME) };
#undef SFM_PREP_NAME
#undef SFM_PREP_ROWS
struct Stats {
    unsigned long long calls[Count];
    double seconds[Count];
};
// The host owns the pool. The callback touches disjoint spans of a live
// stack buffer. RunRanges must join every callback before returning.
using Range=void (*)(void*,int,int);
using RunRanges=int (*)(Range,void*,int);
using Switch=void (*)(unsigned,Stats*,unsigned,RunRanges);
#ifdef CLIENT_DLL
extern Stats *profile;
extern bool optimized;
extern RunRanges run;
inline void count(Kind k,int n){if(profile)profile->calls[k]+=n;}
struct Timer {
    Kind kind;
    Stats *stats;
    double start;
    explicit Timer(Kind k):kind(k),stats(profile),start(stats?Plat_FloatTime():0.){}
    void stop(){
        if(!stats)return;
        stats->seconds[kind]+=Plat_FloatTime()-start;
        ++stats->calls[kind];
        stats=nullptr;
    }
    ~Timer(){stop();}
};
#endif
}
