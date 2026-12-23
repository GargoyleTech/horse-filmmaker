// c27 round 6: soft view of the Qt-era CDmeTransformPath for DoPaint (stock 0x3071f0).
// Same approach as bigfn/0x2ff9c0/transformpath_view.h (elements lane header included under a renamed class,
// read-only); this copy adds the SFM 5-argument DoPaint and the hard-named helpers it calls.
#ifndef C27_DOPAINT_VIEW_H
#define C27_DOPAINT_VIEW_H

#include "tier1/utlvector.h"
#include "tier1/utlrbtree.h"
#include "mathlib/vmatrix.h"
#include "Color.h"
#include "movieobjects/dmelog.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmedag.h"
#include "movieobjects/dmebookmark.h"
#include "movieobjects/dmetimeselection.h"
#include "datamodel/dmehandle.h"

#define CDmeTransformPath CDmeTransformPath_ElementsLaneView
#include "dmetransformpath.h"
#undef CDmeTransformPath

class CMovieDoc
{
public:
	CDmeFilmClip *GetCurrentMovie();
	DmeTime_t GetTime() const;
};

// DECOMP: soft
class CIFMTool
{
public:
	CMovieDoc *GetDocument() { return m_pDoc_344; }
	CDmeTimeSelection *GetTimeSelection();
	void Unk_2cc060( DmeLog_TimeSelection_t &params, int nUnknown );	// 0x2cc060: active time selection params
	char m_pad0[ 0x344 ];
	CMovieDoc *m_pDoc_344;
};

class CDmeTransformPath
{
public:
	void		ResampleLogs( TransformPathContext_t &context, bool bTimeSelection );
	void		RebuildHierarchy( TransformPathContext_t &context );
	void		DoPaint( CDmeFilmClip *pAnimSetClip, CDmeDag *pParent, const int *pViewport, const VMatrix &worldToScreen, bool bManipulating );
protected:
	void		DrawSampleList( CMovieDoc *pDoc, const int *pViewport, const VMatrix &worldToScreen, CUtlVector< Path_t >& list, DmeLog_TimeSelection_t &params, bool bDrawLines, bool bDrawSelection, bool bManipulating );
	void		AddSamplesWorldPos( TransformPathContext_t &context, CUtlVector< Path_t > &list, CUtlRBTree< DmeTransformRefreshInfo, int >& rbKeyTimes, DmeClipStack_t &clipStack );

public:
	float				m_flPathFramesPerSecond;	// +0x00
	int					m_nPathDuration;			// +0x04 (0 = time selection)
	bool				m_bUseKeyTimes : 1;			// +0x08 bit 0
	bool				m_bShowBumpers : 1;			// bit 1 (bumpers and bookmarks)
	bool				m_bFlag2 : 1;
	bool				m_bPlotPointRelative : 1;	// bit 3
	bool				m_bShowPulse : 1;			// bit 4
	bool				m_bFlag5 : 1;
	bool				m_bActive : 1;				// bit 6
	bool				m_bFlag7 : 1;
	int					m_nPendingChange;			// +0x0c (bit 16: time selection)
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

extern "C" CIFMTool *ifm_g_pIFMTool;	// stock 0x10f32568
#define g_pMovieMaker ifm_g_pIFMTool

#endif
