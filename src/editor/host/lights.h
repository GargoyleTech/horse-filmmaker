#pragma once
class IClientTools;
struct SfmMovieFrame;
struct MovieLightOverride {
    int handle;
    float x,y,z,pitch,yaw,roll,fov,fovDelta;
};

// On the client/render thread, after scene evaluation and before rendering.
// Release all handles before client level shutdown or movie object teardown.
// Pass the unscaled GetJitter sample, even when the camera aperture is zero.
// The default represents a single, unjittered interactive or batch view.
bool ApplyMovieLights(IClientTools *tools,const SfmMovieFrame &frame,bool exporting,
                      int sampleIndex=0,int totalSamples=1,float jitterX=0.f,float jitterY=0.f,const MovieLightOverride *overrideLight=nullptr);
void ClearMovieLights(IClientTools *tools);

class IShadowMgr;
class IClientRenderable;
// Diagnostic only. Query the engine after model registration and leaf updates.
void TraceMovieLightReceiver(IShadowMgr *shadows, IClientRenderable *renderable, const char *modelName);
