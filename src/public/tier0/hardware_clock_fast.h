//========= Copyright c Valve Corporation, All rights reserved. ============//
#ifndef TIER0_HARDWARE_TIMER
#define TIER0_HARDWARE_TIMER

#include "tier0/platform.h"

#ifdef GNUC
inline int GetHardwareClockFast( void )
{
	unsigned long long int nRet;
	__asm__ volatile (".byte 0x0f, 0x31" : "=A" (nRet)); // rdtsc
	return ( int ) nRet;
}

#else


#include <intrin.h>


inline int GetHardwareClockFast()
{
	return __rdtsc();
}

#endif

#endif