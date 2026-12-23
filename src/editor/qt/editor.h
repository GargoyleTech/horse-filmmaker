#pragma once
#include "editor_abi.h"
#if defined(SFM_EDITOR_HOST)
#include "frontend_dispatch.h"
#elif defined(SFM_EDITOR_FRONTEND)
#include "host_dispatch.h"
#endif
