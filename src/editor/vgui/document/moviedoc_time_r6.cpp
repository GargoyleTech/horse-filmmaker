// CMovieDoc helpers: monotonic engine client time (shell_qt lane, round 6).
#include "toolframework/ienginetool.h"
#include "tier1/timeutils.h"

extern IEngineTool *enginetools;

// DECOMP: soft
DmeTime_t GetMonotonicClientTime_275640();
static float s_flLastClientTime_f321d0;	// stock 0x10f321d0
// DECOMP: endsoft

// stock 0x10275640: the engine client time, never going backwards.
DmeTime_t GetMonotonicClientTime_275640()
{
	float flTime = enginetools->ClientTime();
	if ( flTime > s_flLastClientTime_f321d0 )
	{
		s_flLastClientTime_f321d0 = flTime;
	}
	return DmeTime_t( s_flLastClientTime_f321d0 );
}
