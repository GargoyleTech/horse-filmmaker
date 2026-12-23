#pragma once
// Snapshot data belongs to the game client and expires when visit returns.
// A set numeric bit means the corresponding point carries raw parameter values.
#define SFM_PARTICLE_CAPTURE "SfmMovieParticleCapture001"
struct MovieParticleSnapshot {
    int id,seed,owner,count;
    const char *name;
    bool emitting;
    unsigned long long numeric;
    const matrix3x4_t *points;
    const int *entities;
};
struct IMovieParticleCapture {
    virtual void Snapshot(void *ctx,void (*visit)(void*,const MovieParticleSnapshot &))=0;
};

#define SFM_MOVIE_PARTICLES "SfmMovieParticles001"
struct IMovieParticles {
    virtual void *Create(const char *name,int seed)=0;
    virtual void Step(void *token,const matrix3x4_t &world,const matrix3x4_t *points,int count,float dt,bool emitting)=0;
    virtual void Release(void *token)=0;
};

// Optional query for live playback tokens. Each output holds three world coordinates.
#define SFM_PARTICLE_BOUNDS "SfmMovieParticleBounds001"
struct IMovieParticleBounds {
    virtual bool GetWorldBounds(void *token,float *mins,float *maxs)=0;
};

// Optional editor interface, leaving SfmMovieParticles001 intact for batch tools.
#define SFM_PARTICLE_CATALOG "SfmMovieParticleCatalog001"
struct IMovieParticleCatalog {
    virtual void List(const char *file,void *ctx,void (*append)(void*,const char*))=0;
    virtual bool Load(const char *file,const char *name)=0;
    virtual bool Controls(const char *name,unsigned long long &used,unsigned long long &numeric)=0;
};

// Binary 5 definition graphs are copied across the DLL boundary. The
// client owns the particle dictionary and the editor owns the session.
#define SFM_PARTICLE_INSTANCES "SfmMovieParticleInstances001"
struct IMovieParticleInstances {
    virtual bool Snapshot(const char *name,void *ctx,void (*copy)(void*,const void*,int))=0;
    virtual void *CreateInstance(const void *id,const void *bytes,int size,int seed)=0;
};

// Separate versioned interface: factory types follow ParticleFunctionType_t.
// Returned names and serialized data are valid only during the callback.
#define SFM_PARTICLE_FACTORIES "SfmMovieParticleFactories001"
struct IMovieParticleFactories {
    virtual void List(int type,void *ctx,void (*append)(void*,const char*))=0;
    virtual bool Default(int type,const char *name,void *ctx,void (*copy)(void*,const void*,int))=0;
};
