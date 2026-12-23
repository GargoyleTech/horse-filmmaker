//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef DMEARCBALLRENDERABLE_H
#define DMEARCBALLRENDERABLE_H
#ifdef _WIN32
#pragma once
#endif

#include "materialsystem/materialsystemutil.h"

typedef enum
{
	NoAxes,
	CameraAxes,
	BodyAxes,
	WorldAxes,
	NSets
} AxisSet_t;

class CDmeArcBallHelper
{
	enum Axis_t
	{
		AXIS_X,
		AXIS_Y,
		AXIS_Z
	};

public:
	CDmeArcBallHelper();
	~CDmeArcBallHelper();

	void Init( const matrix3x4_t& axes, const matrix3x4_t& viewToWorld, float lineLength, float lineWidth );
	// SFM: Init takes a single size (0x22aa10; CIFMTransformManipulator::Paint 0x30d560 +0x8e1)
	// DECOMP: soft
	void Init_22aa10( const matrix3x4_t& axes, const matrix3x4_t& viewToWorld, float flSize );
	// DECOMP: endsoft
	void SetPosition( const Vector &position );

	void SetVisible( bool bVisible );
	bool IsVisible() const;

	// SFM: takes the view-to-world transform (stock 0x229d20 reads a pointer arg at [ebp+8])
	void Render( const matrix3x4_t &viewToWorld );

	void StartDrag();
	void EndDrag();

	void Update( AxisSet_t whichAxes, const Vector& traceOrigin, const Vector& traceForward );

	void GetDelta( Quaternion *pQuat );

protected:
	void SetConstraintAxis( int nAxis );
	int  ComputeConstraintAxis( const Vector& traceOrigin, const Vector& traceForward );
	void ComputeClosesPointOnSphere( const Vector& traceOrigin, const Vector& traceForward, Vector *pvecOutput );
	void ConstrainToAxis( const Vector& pos, int nAxis, Vector *pvecOutput );

	void CheckRebuild();

	matrix3x4_t				m_Axes;
	int						m_ConstraintAxis;
	float					m_flLineLength;
	// SFM: m_flLineWidth removed -- stock ctor 0x22a4c0 has no store at +0x38 and m_Verts
	// sits at +0x38 (dtor 0x22a430 destroys +0x38, material ref at +0xf8); CheckRebuild 0x22a590
	// derives the width as m_flLineLength * 0.02f.

	CUtlVector< Vector >	m_Verts;
	CUtlVector< Vector >	m_FinalVerts[ 3 ];
	bool					m_bRebuild;

	AxisSet_t				m_whichAxes;
	Vector					m_LastTrace;

	bool					m_bIsVisible;

	bool					m_bDragging;
	// 3d position of drag start click
	Vector					m_vecDown;
	Vector					m_vecNow;

	Quaternion				m_Delta;
	matrix3x4_t				m_Start;

	CMaterialReference		m_TranslucentSingleColor;

	matrix3x4_t				m_viewToWorld;
};

#endif // DMEARCBALLRENDERABLE_H
