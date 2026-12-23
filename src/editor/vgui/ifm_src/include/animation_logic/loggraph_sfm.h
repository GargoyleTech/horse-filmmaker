// CLogGraph as compiled into SFM's ifm.dll. Same field layout as public/sfmobjects/loggraph.h, but the
// SFM build has older drawing helpers (GetPixelForTime takes no round style, etc). Do not include together
// with sfmobjects/loggraph.h.
#ifndef ANIMLOGIC_LOGGRAPH_SFM_H
#define ANIMLOGIC_LOGGRAPH_SFM_H
#pragma once
#include "vgui/VGUI.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmelog.h"
#include "materialsystem/materialsystemutil.h"
#include "Color.h"

class IMesh;
class SoftLogData_t;

class CLogGraph
{
public:
	struct ColorSettings_t
	{
		Color m_BackgroundColor;
		Color m_TimeBoundsColor;
		Color m_GridColor;
		Color m_FontColor;
		Color m_CurveColor;
		Color m_SegmentColor;
		Color m_SelectionColor;
		Color m_CrossHairColor;
		Color m_KeyColor;
		Color m_KeySelectedColor;
		Color m_KeyAddColor;
		Color m_KeyRemoveColor;
		Color m_TangentColor;
		Color m_BrokenTangentColor;
		Color m_CurveColorX;
		Color m_CurveColorY;
		Color m_CurveColorZ;
	};

	float GetPixelsPerSecond() const;
	float GetPixelsPerUnit() const;
	void DrawTimeRangeBounds( DmeTime_t startTime, DmeTime_t endTime );

// DECOMP: soft
	int GetPixelForTime( DmeTime_t time ) const;
	int GetPixelForValue( float value, float flMin, float flMax ) const;
	void DrawText( int x, int y, const wchar_t *pText, const Color &color ) const;
	void DrawText( int x, int y, const wchar_t *pText ) const;
	void DrawCrosshair( int x, int y ) const;
	void GetPointRect( float flValue, DmeTime_t time, float flMin, float flMax, Rect_t &rect ) const;
	// stock 0x75ebc0: dispatch on the log's data type to the typed DrawLogT< T > (0x75d1f0 bool, 0x75d480 int,
	// 0x75d710 float, 0x75d9f0 Color, 0x75dcb0 Vector2D, 0x75df90 Vector, 0x75e2c0 Vector4D, 0x75e5f0 QAngle,
	// 0x75e8d0 Quaternion). pMins/pMaxs are per-layer value ranges or NULL; pMesh NULL means the dynamic mesh.
	void DrawLog( CDmeLog *pLog, const DmeClipStack_t &stack, int nLayerMask, DmeTime_t tStart, DmeTime_t tEnd, const Color &color, const float *pMins, const float *pMaxs, IMesh *pMesh );
	template< class T > void DrawLogT( CDmeTypedLog< T > *pLog, const DmeClipStack_t &stack, int nLayerMask, DmeTime_t tStart, DmeTime_t tEnd, const Color &color, const float *pMins, const float *pMaxs, IMesh *pMesh );
	// One layer of DrawLogT< T > (inlined into it in stock, as portal2's DrawLogLayer).
	template< class T > void DrawLogLayerT( const CDmeTypedLog< T > *pLog, const CDmeTypedLogLayer< T > *pLayer, const DmeClipStack_t &stack, int nLayerMask, bool bSubLayer, DmeTime_t minTime, DmeTime_t maxTime, const Color &color, const float *pMins, const float *pMaxs, IMesh *pMesh );
	// The per-type key drawing step DrawLogT< T > hands its display keys to (0x75a090 for float; one per type).
	template< class T > void DrawLogKeysT( CUtlVector< LogKeyValue_t< T > > &displayKeys, int nLayerMask, bool bSubLayer, DmeTime_t logMinTime, DmeTime_t logMaxTime, const Color &color, const float *pMins, const float *pMaxs, IMesh *pMesh );
	// Drawing of the log data object (see animation_logic/loggraph_logdata_soft.h): 0x75be40 draws the segments
	// between keys, 0x75c0f0 the keys, 0x75ee20 everything (plus the curve outside the first / last key).
	void Unk_75be40( SoftLogData_t *pData, const DmeClipStack_t &stack, const float *pMins, const float *pMaxs, IMesh *pMesh );
	void Unk_75c0f0( SoftLogData_t *pData, const DmeClipStack_t &stack, const float *pMins, const float *pMaxs, IMesh *pMesh );
	void Unk_75ee20( SoftLogData_t *pData, const DmeClipStack_t &stack, bool bUseRanges );
// DECOMP: endsoft

private:
	IMesh *GetDynamicRenderMesh() const;

public:
	CMaterialReference m_pMaterial;
	vgui::HFont m_hFont;
	int m_nPointSize;
	const float m_flMinScale;
	const float m_flMaxScale;
	float m_flMinValue;
	float m_flMaxValue;
	DmeTime_t m_MinTime;
	DmeTime_t m_MaxTime;
	int m_nScreenPosX;
	int m_nScreenPosY;
	int m_nAreaX;
	int m_nAreaY;
	int m_nAreaWidth;
	int m_nAreaHeight;
	ColorSettings_t m_ColorSettings;
};

#endif
