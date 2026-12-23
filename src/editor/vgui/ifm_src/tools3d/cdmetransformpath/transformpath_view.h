// Soft view of the Qt-era CDmeTransformPath for DrawSampleList (stock 0x2ff9c0) and its bookmark helper
// (stock 0x2ff400). Data layout from ifm_sfm/elements/dmetransformpath.h (read-only, included under a renamed
// class); this copy only adds the SFM bitfield names and the 8-argument DrawSampleList.
#ifndef BIGFN_2FF9C0_TRANSFORMPATH_VIEW_H
#define BIGFN_2FF9C0_TRANSFORMPATH_VIEW_H

#include "tier1/utlvector.h"
#include "mathlib/vmatrix.h"
#include "Color.h"
#include "movieobjects/dmelog.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmedag.h"
#include "datamodel/dmehandle.h"

#define CDmeTransformPath CDmeTransformPath_ElementsLaneView
#include "dmetransformpath.h"
#undef CDmeTransformPath

class CMovieDoc
{
public:
	CDmeFilmClip *GetCurrentMovie();
	bool IsPreviewing() const;
};

bool ScreenTransformFromMatrix( const VMatrix &worldToScreen, const Vector &point, Vector &screen );

// DECOMP: soft
void DrawRing_Unknown( float x, float y, float flInner, float flOuter, int nSegments, const Color &c1, const Color &c2, float flUnknown );
void Sub_2dcf60( float x0, float y0, float x1, float y1, float z, const Color &clr );
void Sub_2df590( float x0, float y0, float x1, float y1, float z, const Color &clr );
void Sub_2df860( float x0, float y0, float z0, float x1, float y1, float z1, const Color &clr );
void DrawPentagon_2e0400( float x, float y, float w, float h, float z, const Color &clr );

class CDmeTransformPath
{
protected:
	void		DrawSampleList( CMovieDoc *pDoc, const int *pViewport, const VMatrix &worldToScreen, CUtlVector< Path_t >& list, DmeLog_TimeSelection_t &params, bool bDrawLines, bool bDrawSelection, bool bManipulating );
	void		ComputeFaceColor( Path_t &path, DmeTime_t t, const DmeLog_TimeSelection_t &params, int nFlags, Color &clr, Color &clrBorder, float &flMaxBorder ) const;

public:
	float				m_flPathFramesPerSecond;	// +0x00
	int					m_nPathDuration;			// +0x04 (0 = time selection)
	bool				m_bUseKeyTimes : 1;			// +0x08 bit 0
	bool				m_bFlag1 : 1;
	bool				m_bFlag2 : 1;
	bool				m_bPlotPointRelative : 1;	// bit 3
	bool				m_bShowPulse : 1;			// bit 4
	bool				m_bFlag5 : 1;
	bool				m_bActive : 1;				// bit 6
	bool				m_bFlag7 : 1;
	int					m_nPendingChange;			// +0x0c
	DmeTime_t			m_tPulseResetTime;			// +0x10
	CUtlVector< Path_t >	m_WorldPos;				// +0x14
	TransformPathContext_t	m_Context;				// +0x28
	Color				m_Colors[ 9 ][ 2 ];			// +0xd4
	Color				m_clrConnectorLine;			// +0x11c
	Color				m_clrSelectionBox;
	Color				m_clrSelectionBoxBorder;
	Vector				m_vecLocal;					// +0x128
	Vector				m_vecWorld;
};
// DECOMP: endsoft

#endif
