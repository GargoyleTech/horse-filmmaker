// Unregistered diagnostic wrapper. Only slots 0 through 38 exist.
#pragma once
#include "eiface.h"
#include "legacy_engine_server022_prefix.h"

typedef SfmEngineServer022Prefix<IVEngineServer, soundlevel_t> SfmServer022DonorPrefix;

// The backend must outlive the wrapper. A null backend returns null.
SfmServer022DonorPrefix *CreateSfmServer022DonorPrefix(IVEngineServer *backend);
void DestroySfmServer022DonorPrefix(SfmServer022DonorPrefix *prefix);
