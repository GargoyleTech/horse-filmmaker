#ifndef VGUI_VPROF_IMPORTS_H
#define VGUI_VPROF_IMPORTS_H

// The two VProf panels call tier0's exported CVProfile and CVProfNode methods.
// Include the dependencies first so their own inline functions stay optimized.
#include "tier0/dbg.h"
#include "tier0/fasttimer.h"
#include "tier0/l2cache.h"
#include "tier0/threadtools.h"
#include "tier0/vprof_sn.h"
#include "tier0/vprof_telemetry.h"

#pragma optimize("", off)
#include "tier0/vprof.h"
#pragma optimize("", on)

#endif
