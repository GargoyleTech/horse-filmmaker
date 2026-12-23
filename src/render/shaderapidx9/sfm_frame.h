#pragma once

bool SfmTextureMemory(IDirect3DDevice9 *device, UINT64 *available);
bool SfmVolumeEnabled();
void SfmReleaseVolumeShaders();
void SfmTryReadableBackDepth(IDirect3DDevice9 *device, IDirect3DSurface9 **surface);
bool SfmCreateReadableDepth(IDirect3DDevice9 *device, UINT width, UINT height,
                            D3DFORMAT format, IDirect3DSurface9 **out);
bool SfmDrawLightShaft(IDirect3DDevice9 *device, const float *normal, const float *slices);
