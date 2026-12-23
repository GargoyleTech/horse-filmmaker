#pragma once
struct SfmMovieFrame;
class CDmeClip;
void ResetOverlaySurfaces();
// True when RenderMovieOverlay changes the image for this FX clip:
// material overlays, and active color correction, HSL grain, viewport
// text and engine post clips.
bool MovieFxClipRendered(CDmeClip *fx);
bool PreviewOverlayMaterial(const char *name,int frame,void *context,void(*send)(void*,const unsigned char*,int,int,bool,int,int,float,bool));
// Extra per-pixel float layers (depth and EXR AOVs, `channels` interleaved
// floats per pixel) that follow viewport FX clip geometry so they stay
// registered with the beauty. Overlay and color effects leave them alone.
struct MovieFxLayer { float* data; int channels; };
// Top-down BGR888, no row padding. A camera frame must already contain its
// rendered image. Returns false for missing or unsupported overlay materials.
// layers: float depth that accompanies an 8-bit beauty (PNG/TGA + Depth).
// reference: the frame size that text, placed overlays and grain are laid out
// for. An interactive viewport passes the render size, so they keep their place
// and size in the picture at any on-screen size. Null lays them out in output
// pixels, as exports do.
struct MovieOverlayReference{int width,height;};
bool RenderMovieOverlay(const SfmMovieFrame& frame, int width, int height, unsigned char* bgr,
                        const MovieFxLayer* layers=nullptr, int layerCount=0, const MovieOverlayReference* reference=nullptr);
// Top-down packed RGB32F after the SFM combine shader's display transfer.
// Float channels are unbounded, including values brighter than display white.
bool RenderMovieOverlayFloat(const SfmMovieFrame& frame, int width, int height, float* rgb, float* overlay=nullptr,
                             const MovieFxLayer* layers=nullptr, int layerCount=0);
