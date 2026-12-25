#pragma once
class IClientTools;
struct SfmMovieFrame;
struct MovieLightOverride {
    int handle;
    float x,y,z,pitch,yaw,roll,fov,fovDelta;
};

// Call on the client/render thread after evaluation, before rendering.
// Release handles before level shutdown; pass unscaled GetJitter sample.
bool ApplyMovieLights(IClientTools *tools,const SfmMovieFrame &frame,bool exporting,
                      int sampleIndex=0,int totalSamples=1,float jitterX=0.f,float jitterY=0.f,const MovieLightOverride *overrideLight=nullptr);
void ClearMovieLights(IClientTools *tools);

class IShadowMgr;
class IClientRenderable;
// Diagnostic only. Query the engine after model registration and leaf updates.
void TraceMovieLightReceiver(IShadowMgr *shadows, IClientRenderable *renderable, const char *modelName);
