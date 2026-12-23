//====== Soft view of CRotationManipulatorHelper for the drag at 0x25cc60 (vftable slot 10) ======
// Layout from include/tools3d/manipulatorhelper.h (tools3d lane). Slot 10 takes 7 dword args (ret 0x1c):
// (int x, int y, const VMatrix &worldToScreen, const matrix3x4_t &camera, three unused).
#ifndef BIGFN_25CC60_SOFT_H
#define BIGFN_25CC60_SOFT_H
#pragma once

#include "mathlib/mathlib.h"
#include "mathlib/vector.h"
#include "mathlib/vmatrix.h"
#include "collisionutils.h"

// DECOMP: soft
class CBaseTransformManipulatorHelper
{
public:
	virtual const char *GetModeName() = 0;									// 0
	virtual bool IsTranslating() { return false; }							// 1
	virtual bool IsRotating() { return false; }								// 2
	virtual bool IsScreenTranslating() { return false; }					// 3
	virtual bool IsPivotTranslating() { return false; }						// 4
	virtual bool HasHoverMode() = 0;										// 5
	virtual void ClearMode() = 0;											// 6
	virtual void Slot7() = 0;
	virtual void Slot8() = 0;
	virtual void Slot9() = 0;
	virtual void Drag( int x, int y, const VMatrix &worldToScreen, const matrix3x4_t &camera, int a4, int a5, int a6 ) = 0;	// 10

	Vector GetAxis( int nAxis );
	Vector GetPivot()
	{
		if ( m_bPivotSet )
			return m_vecPivot;
		return Vector( m_Transform[0][3], m_Transform[1][3], m_Transform[2][3] );
	}

	matrix3x4_t m_StartTransform;	// 0x04
	matrix3x4_t m_Transform;		// 0x34
	Vector m_vecPivot;				// 0x64
	bool m_bPivotSet;				// 0x70
	bool m_bEnabled;				// 0x71
	bool m_bDragging;				// 0x72
	bool m_bLocalSpace;				// 0x73
};

class CRotationManipulatorHelper : public CBaseTransformManipulatorHelper
{
public:
	virtual void Drag( int x, int y, const VMatrix &worldToScreen, const matrix3x4_t &camera, int a4, int a5, int a6 );

	int m_nMode;			// 0x74
	Vector m_vecHit;		// 0x78
	Vector m_vecStartHit;	// 0x84
	Vector m_vecAxis;		// 0x90
	float m_flAngle;		// 0x9c
};

float ComputeWorldScale_2dcff0( const Vector &vPos, const VMatrix &mat );	// 0x2dcff0
bool ScreenToWorldRay_2de280( float x, float y, const VMatrix &mat, Vector *pOrigin, Vector *pDir );	// 0x2de280
float Sub_2dd410( const Vector &a, const Vector &b, Vector *pAxis );	// 0x2dd410
Vector RingDragPoint_Unk_2dd720( const Vector &vOrigin, const Vector &vDir, const Vector &vFwd, const Vector &vCenter, const Vector &vAxis, float flScale );	// 0x2dd720
float Unk_258260( float flBase, float flAngle );	// 0x258260
void BuildRotationAboutPoint_Unknown( const Vector &pt, const Vector &axis, float flRadians, matrix3x4_t &out );	// 0x259310
// DECOMP: endsoft

#endif
