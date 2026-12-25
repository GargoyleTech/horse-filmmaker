#pragma once
#include "interface.h"
class IClientTools;
struct SfmMovieFrame;

bool InitMovieModels(CreateInterfaceFn engineFactory,CreateInterfaceFn clientFactory);
bool ApplyMovieModels(IClientTools *client, const SfmMovieFrame &frame,bool publish=true);
void ShutdownMovieWorkers();
void MoviePrepGroup(bool begin);
void SetMovieNormalPass(bool active);
int RunMoviePrepRanges(void (*task)(void*,int,int),void *context,int count);
void ClearMovieModels(IClientTools *client);
#ifdef SFM_QT_EDITOR
bool MovieModelBounds(int handle,float *mins,float *maxs);
class IMatRenderContext;
class CViewSetup;
void DrawMovieViewTargets(IMatRenderContext *ctx,const CViewSetup &view,bool authored=true,bool debug=false);
// Puppet/particle debug boxes (six floats: world mins, maxs).
void DrawMovieDebug(IMatRenderContext *ctx,const CViewSetup &view,const float *boxes,int boxCount);
bool MovieDebugVar(const char *name,bool fallback=false);
// Drops the cached ConVar pointers; call before the variables are deleted.
void ResetMovieDebugVars();
#endif
