#pragma once
// In-process AMD64 API. The caller provides the connected filesystem and
// vstdlib factories through factory. The host owns the data model lifecycle.
typedef void* (*CreateInterfaceFn)(const char*,int*);
class CDmElement;
class CDmeFilmClip;
void SfmMovieDrivenTransforms(CDmeFilmClip*,void (*visit)(const void *transformId,bool rotation));
class CDmeCamera;
class CDmeDag;
class CDmeGameModel;
class CDmeGameSprite;
class CDmeProjectedLight;
struct SfmMovieFrame {
    CDmElement *root;
    CDmeFilmClip *film;
    CDmeFilmClip *shot;
    CDmeCamera *camera;
    CDmeGameModel *const *models;
    CDmeProjectedLight *const *lights;
    int modelCount,lightCount;
    int frame,frameCount,globalTicks,shotTicks;
    int playChannels,passChannels;
    double fps;
    CDmeDag *const *events, *const *particles;
    int eventCount,particleCount;
    CDmeGameSprite *const *sprites;
    int spriteCount;
};
extern "C" {
bool SfmMovieInit(CreateInterfaceFn factory);
bool SfmMovieOpen(const char *filename,char *mapname,int size);
// Release the document and invalidate all borrowed frames, keeping the DMX host alive.
void SfmMovieClose();
const char *SfmMovieOpenError();
// Frames are zero based. A successful evaluation can have no 3D camera,
// e.g. an empty lead-in. All pointers are borrowed until the next call.
bool SfmMovieEvaluate(int frame,SfmMovieFrame *out);
// Compare temporary effect activation with the previous preview frame.
bool SfmMoviePreview(int frame,int previousFrame,CDmeFilmClip *previousShot,
                     bool triggerOnDeactivate,SfmMovieFrame *out);
// Pass a shallow copy of the current sample to draw a work camera or
// light. First-person shots use separate world model and sprite lists.
void SfmMovieWorkModels(SfmMovieFrame *view);
// Sample the shutter interval in global 1/10000-second ticks. Keep the
// center frame's shot even when a sample falls on the other side of a cut.
bool SfmMovieSample(int frame,int offset,CDmeFilmClip *shot,SfmMovieFrame *out);
// A synchronous shutter group has a fixed channel layout. End it before
// returning to the editor event loop, even if sampling fails.
void SfmMovieGroup(bool begin,bool cacheOperators=true);
// Declare the current frame's inclusive shutter offset window so constant
// CM_PLAY channels can be identified once on the initial sample and skipped
// on subsequent shutter steps inside the active SfmMovieGroup.
void SfmMovieShutterWindow(int minOffset,int maxOffset,bool pruneChannels);
// Sample a proposed shot edge without mutating the film track. The clip
// pointer is compared against live children before it is used.
bool SfmMovieEdge(int frame,const void *clip,int globalTicks,int mediaTicks,SfmMovieFrame *out);
float SfmMovieParticleAge(CDmeDag* particle);
int SfmMovieParticleStop(CDmeDag* particle);
void SfmMovieShutdown();
}
