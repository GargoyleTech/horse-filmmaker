//========= Copyright � 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: SSE Math primitives.
//
//=====================================================================================//

#include <math.h>
#include <float.h>	// needed for flt_epsilon
#include "basetypes.h"
#include "tier0/dbg.h"
#include "mathlib/mathlib.h"
#include "mathlib/vector.h"
#include "sse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static const uint32 _sincos_masks[]	  = { (uint32)0x0,  (uint32)~0x0 };
static const uint32 _sincos_inv_masks[] = { (uint32)~0x0, (uint32)0x0 };

//-----------------------------------------------------------------------------
// Macros and constants required by some of the SSE assembly:
//-----------------------------------------------------------------------------

#ifdef _WIN32
	#define _PS_EXTERN_CONST(Name, Val) \
		const __declspec(align(16)) float _ps_##Name[4] = { Val, Val, Val, Val }

	#define _PS_EXTERN_CONST_TYPE(Name, Type, Val) \
		const __declspec(align(16)) Type _ps_##Name[4] = { Val, Val, Val, Val }; \

	#define _EPI32_CONST(Name, Val) \
		static const __declspec(align(16)) __int32 _epi32_##Name[4] = { Val, Val, Val, Val }

	#define _PS_CONST(Name, Val) \
		static const __declspec(align(16)) float _ps_##Name[4] = { Val, Val, Val, Val }
#elif POSIX
	#define _PS_EXTERN_CONST(Name, Val) \
		const float _ps_##Name[4] __attribute__((aligned(16))) = { Val, Val, Val, Val }

	#define _PS_EXTERN_CONST_TYPE(Name, Type, Val) \
		const Type _ps_##Name[4]  __attribute__((aligned(16))) = { Val, Val, Val, Val }; \

	#define _EPI32_CONST(Name, Val) \
		static const int32 _epi32_##Name[4]  __attribute__((aligned(16))) = { Val, Val, Val, Val }

	#define _PS_CONST(Name, Val) \
		static const float _ps_##Name[4]  __attribute__((aligned(16))) = { Val, Val, Val, Val }
#endif

_PS_EXTERN_CONST(am_0, 0.0f);
_PS_EXTERN_CONST(am_1, 1.0f);
_PS_EXTERN_CONST(am_m1, -1.0f);
_PS_EXTERN_CONST(am_0p5, 0.5f);
_PS_EXTERN_CONST(am_1p5, 1.5f);
_PS_EXTERN_CONST(am_pi, (float)M_PI);
_PS_EXTERN_CONST(am_pi_o_2, (float)(M_PI / 2.0));
_PS_EXTERN_CONST(am_2_o_pi, (float)(2.0 / M_PI));
_PS_EXTERN_CONST(am_pi_o_4, (float)(M_PI / 4.0));
_PS_EXTERN_CONST(am_4_o_pi, (float)(4.0 / M_PI));
_PS_EXTERN_CONST_TYPE(am_sign_mask, int32, 0x80000000);
_PS_EXTERN_CONST_TYPE(am_inv_sign_mask, int32, ~0x80000000);
_PS_EXTERN_CONST_TYPE(am_min_norm_pos,int32, 0x00800000);
_PS_EXTERN_CONST_TYPE(am_mant_mask, int32, 0x7f800000);
_PS_EXTERN_CONST_TYPE(am_inv_mant_mask, int32, ~0x7f800000);

_EPI32_CONST(1, 1);
_EPI32_CONST(2, 2);

_PS_CONST(sincos_p0, 0.15707963267948963959e1f);
_PS_CONST(sincos_p1, -0.64596409750621907082e0f);
_PS_CONST(sincos_p2, 0.7969262624561800806e-1f);
_PS_CONST(sincos_p3, -0.468175413106023168e-2f);

#ifdef PFN_VECTORMA
void  __cdecl _SSE_VectorMA( const float *start, float scale, const float *direction, float *dest );
#endif

//-----------------------------------------------------------------------------
// SSE implementations of optimized routines:
//-----------------------------------------------------------------------------



// x64 translation of mathlib/sse.cpp's Win32 inline assembly.
float FASTCALL _SSE_VectorNormalize(Vector &vec)
{
    if (!(vec.x || vec.y || vec.z)) return 0.0f;
    const float len = sqrtf(vec.x*vec.x + vec.y*vec.y + vec.z*vec.z);
    const float scale = _mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(len)));
    vec.x *= scale; vec.y *= scale; vec.z *= scale;
    return len;
}

static float quarterSin(float fraction)
{
    const float sq = fraction*fraction;
    return (((_ps_sincos_p3[0]*sq + _ps_sincos_p2[0])*sq + _ps_sincos_p1[0])*sq + _ps_sincos_p0[0])*fraction;
}

void FastSinCos(float x, float *s, float *c)
{
    const float a = fabsf(x * _ps_am_2_o_pi[0]);
    const unsigned q = _mm_cvttss_si32(_mm_set_ss(a));
    const float f = a - float(q);
    const float sy = (q & 1) ? 1.f-f : f;
    const float cy = (q & 1) ? f : 1.f-f;
    const bool negative = !!_mm_movemask_ps(_mm_set_ss(x));
    *s = quarterSin((negative != !!(q & 2)) ? -sy : sy);
    *c = quarterSin(((q+1)&2) ? -cy : cy);
}

float FastCos(float x)
{
    const float a = (fabsf(x) + _ps_am_pi_o_2[0]) * _ps_am_2_o_pi[0];
    const unsigned q = _mm_cvttss_si32(_mm_set_ss(a));
    const float f = a - float(q);
    const float y = (q & 1) ? 1.f-f : f;
    return quarterSin((q&2) ? -y : y);
}

void VectorTransformSSE(const float *in, const matrix3x4_t &m, float *out)
{
    for (int i=0; i<3; ++i) out[i] = DotProduct(in,m[i]) + m[i][3];
}

void VectorRotateSSE(const float *in, const matrix3x4_t &m, float *out)
{
    for (int i=0; i<3; ++i) out[i] = DotProduct(in,m[i]);
}

void _SSE_VectorMA(const float *start, float scale, const float *dir, float *out)
{
    for (int i=0; i<3; ++i) out[i] = start[i]+scale*dir[i];
}
