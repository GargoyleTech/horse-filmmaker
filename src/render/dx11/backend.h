#pragma once
#include "film_passes.h"

// The Source material and mesh code hands us its existing command interface.
// Only adapter discovery uses IDirect3D9. No D3D9 rendering device is created.
IDirect3DDevice9 *SfmCreateDX11Device(IDirect3D9 *adapters, UINT ordinal, HWND window,
                                     DWORD flags, D3DPRESENT_PARAMETERS &params, bool debug, bool threaded);
// Null when the Direct3D 11 device is not in use.
SfmFilmPasses *SfmDX11FilmPasses();

// GetData flag of this device: wait up to a millisecond for the result
// without keeping a processor busy.
constexpr DWORD SfmGetDataWait = 0x40000000;

// Seconds that the exporter waited for visibility queries, for the log.
extern double SfmQueryWaitSeconds;
extern unsigned SfmQueryWaits;
