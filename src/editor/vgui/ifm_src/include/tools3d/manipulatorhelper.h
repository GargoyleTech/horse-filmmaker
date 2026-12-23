//====== SFM 3D manipulator helpers (reconstructed, tools3d lane) ======
// CBaseTransformManipulatorHelper (vftable 0xae1454) and the three concrete helpers
// CTranslationManipulatorHelper (0xae1494), CRotationManipulatorHelper (0xae1584),
// CUberScreenManipulatorHelper (0xae1624). Stock code 0x258f60-0x25e620. Class names are RTTI (hard);
// the member names are reconstructions (soft). No virtual destructor: slot 0 is the mode name.
#ifndef SFM_TOOLS3D_MANIPULATORHELPER_H
#define SFM_TOOLS3D_MANIPULATORHELPER_H
#pragma once

#include "mathlib/mathlib.h"
#include "mathlib/vector.h"

// DECOMP: soft
class CManipView_Unknown;

class CBaseTransformManipulatorHelper
{
public:
	CBaseTransformManipulatorHelper() : m_vecPivot( vec3_origin )
	{
		m_bPivotSet = false;
		m_bEnabled = false;
		m_bDragging = false;
		m_bLocalSpace = false;
		SetIdentityMatrix( m_Transform );
		SetIdentityMatrix( m_StartTransform );
	}

	virtual const char *GetModeName() = 0;									// 0
	virtual bool IsTranslating() { return false; }							// 1
	virtual bool IsRotating() { return false; }								// 2
	virtual bool IsScreenTranslating() { return false; }					// 3
	virtual bool IsPivotTranslating() { return false; }						// 4
	virtual bool HasHoverMode() = 0;										// 5
	virtual void ClearMode() = 0;											// 6
	virtual bool HitTest( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat ) = 0;	// 7
	virtual void UpdateHover( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat ) = 0;	// 8
	virtual bool BeginDrag( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat ) = 0;	// 9
	virtual void Drag_Slot10() = 0;											// 10
	virtual void EndDrag();													// 11
	virtual float GetRotation( Vector &axis );								// 12
	virtual void Draw_Slot13() = 0;											// 13
	virtual void Slot14() = 0;												// 14

	void SetTransform( const matrix3x4_t &m );
	void GetDelta( matrix3x4_t &out );
	Vector GetAxis( int nAxis );
	void SetPivot( const Vector &v );
	Vector GetPivot();
	Vector GetPivotOffset();
	matrix3x4_t GetCurrentTransform();

	matrix3x4_t m_StartTransform;	// 0x04
	matrix3x4_t m_Transform;		// 0x34
	Vector m_vecPivot;				// 0x64
	bool m_bPivotSet;				// 0x70
	bool m_bEnabled;				// 0x71
	bool m_bDragging;				// 0x72
	bool m_bLocalSpace;				// 0x73
};

bool IsInRotateRing_Unknown( float dx, float dy );
Vector ArcballVector_Unknown( float x0, float y0, float flUnused, float x1, float y1, const matrix3x4_t &m );
void BuildRotationAboutPoint_Unknown( const Vector &pt, const Vector &axis, float flRadians, matrix3x4_t &out );

class CTranslationManipulatorHelper : public CBaseTransformManipulatorHelper
{
public:
	CTranslationManipulatorHelper();
	virtual const char *GetModeName();
	virtual bool IsTranslating() { return m_bDragging; }
	virtual bool IsScreenTranslating();
	virtual bool HasHoverMode();
	virtual void ClearMode();
	virtual bool HitTest( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual void UpdateHover( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual bool BeginDrag( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual void Drag_Slot10();
	virtual void Draw_Slot13();
	virtual void Slot14();

	int Pick( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );

	int m_nMode;		// 0x74
	int m_nLastX;	// 0x78
	int m_nLastY;	// 0x7c
	int m_nOfsX;	// 0x80
	int m_nOfsY;	// 0x84
};

class CRotationManipulatorHelper : public CBaseTransformManipulatorHelper
{
public:
	CRotationManipulatorHelper();
	virtual const char *GetModeName();
	virtual bool IsRotating() { return true; }
	virtual bool HasHoverMode();
	virtual void ClearMode();
	virtual bool HitTest( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual void UpdateHover( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual bool BeginDrag( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual void Drag_Slot10();
	virtual void EndDrag();
	virtual float GetRotation( Vector &axis );
	virtual void Draw_Slot13();
	virtual void Slot14();

	int Pick( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat, Vector &hit );

	int m_nMode;		// 0x74
	Vector m_vecHit;		// 0x78
	Vector m_vecStartHit;	// 0x84
	Vector m_vecAxis;		// 0x90
	float m_flAngle;		// 0x9c
};

class CUberScreenManipulatorHelper : public CBaseTransformManipulatorHelper
{
public:
	CUberScreenManipulatorHelper();
	virtual const char *GetModeName();
	virtual bool IsTranslating();
	virtual bool IsRotating();
	virtual bool IsScreenTranslating();
	virtual bool IsPivotTranslating();
	virtual bool HasHoverMode();
	virtual void ClearMode();
	virtual bool HitTest( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual void UpdateHover( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual bool BeginDrag( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	virtual void Drag_Slot10();
	virtual void EndDrag();
	virtual float GetRotation( Vector &axis );
	virtual void Draw_Slot13();
	virtual void Slot14();

	int Pick( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );
	bool IsOverPivot( int x, int y, const CManipView_Unknown *pView, const matrix3x4_t &mat );

	int m_nMode;		// 0x74
	int m_nLastX;		// 0x78
	int m_nLastY;		// 0x7c
	int m_nStartX;		// 0x80
	int m_nStartY;		// 0x84
	Vector m_vecAxis;	// 0x88
	float m_flAngle;	// 0x94
};
// DECOMP: endsoft

#endif
