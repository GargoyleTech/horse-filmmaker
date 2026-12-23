// CLogGraph view for DrawBackground (stock 0x7587f0). Same layout as include/animation_logic/loggraph_sfm.h
// (read-only there); declared again here because DrawBackground is missing from that header. Do not include
// both in one TU.
#ifndef BIGFN_7587F0_LOGGRAPH_BG_H
#define BIGFN_7587F0_LOGGRAPH_BG_H
#pragma once
#include "vgui/VGUI.h"
#include "movieobjects/dmeclip.h"
#include "materialsystem/materialsystemutil.h"
#include "Color.h"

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

	void DrawBackground( bool bDrawGrid, const DmeFramerate_t &framerate, bool bDisplayFrames, const DmeClipStack_t &shotToRoot ) const;

	float GetPixelsPerSecond() const
	{
		int nRange = m_MaxTime.GetTenthsOfMS() - m_MinTime.GetTenthsOfMS();
		return float( m_nAreaWidth * 10000 ) / nRange;
	}
// DECOMP: soft
	int GetPixelForTime( DmeTime_t time ) const;
	int GetPixelForValue( float value ) const;
// DECOMP: endsoft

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
