// c13 local copy of include/grapheditor_vgui/grapheditor_undo_vgui.h (read-only original) with an inline
// CUndoGraphEditorMoveKeys ctor (stock 0x720560 inlines it). Do not include together with the original.
// CUndoGraphEditorModifyKeys (VGUI graph editor, vftable 0xbc1edc) and its per-curve key
// snapshots (grapheditor_vgui lane).
// The stock fact table already names 0x71fff0 CUtlVector< LogPreview_t >::Purge (from the Qt
// twin CQUndoGraphEditorModifyKeys), so the 0x8c-byte snapshot keeps that name here; it is not
// the 0x20-byte animation LogPreview_t of logpreview_sfm.h (do not include both).
// DECOMP: soft=??1LogPreview_t@@QAE@XZ,??0LogPreview_t@@QAE@XZ
#ifndef GRAPHEDITOR_UNDO_VGUI_H
#define GRAPHEDITOR_UNDO_VGUI_H
#pragma once

#include "grapheditor_vgui_c13.h"
#include "datamodel/idatamodel.h"
#include "datamodel/dmehandle.h"
#include "tier1/utlvector.h"

// DECOMP: soft
// One key of a curve snapshot (0x34 bytes).
struct GraphKeyState_t
{
	GraphKeyState_t() : m_nComponent( -1 ), m_nOrder( -1 ), m_nIndex( -1 ) {}

	int									m_nComponent;	// +0x00
	int									m_nOrder;		// +0x04
	int									m_nIndex;		// +0x08
	CDmeHandle< CDmeGraphEditorCurve >	m_hCurve;		// +0x0c
	DmeTime_t							m_Time;			// +0x10
	float								m_flValue;		// +0x14
	DmeTime_t							m_InTime;		// +0x18
	float								m_flInDelta;	// +0x1c
	float								m_flUnk20;		// +0x20
	DmeTime_t							m_OutTime;		// +0x24
	float								m_flOutDelta;	// +0x28
	int									m_nUnk2c[ 2 ];	// +0x2c
};
// DECOMP: endsoft

// DECOMP: soft
// The snapshot body; its implicit dtor is the out-of-line 0x71e4b0. The ifm_donor lane binds
// ??1LogPreview_t@@QAE@XZ (another LogPreview_t) at 0x1df300, so LogPreview_t only wraps this
// base and its own implicit dtor inlines to the base dtor call.
struct LogPreviewData_71e4b0
{
	CDmeHandle< CDmeGraphEditorCurve >	m_hCurve;		// +0x00
	CUtlVector< GraphKeyState_t >		m_Keys;			// +0x04
	CLogLayerSampleData					*m_pSampleData;	// +0x18
	CUtlVector< int >					m_Unk1c[ 4 ];	// +0x1c
	int									m_nUnk6c[ 8 ];	// +0x6c
};
// DECOMP: endsoft

struct LogPreview_t : public LogPreviewData_71e4b0
{
};

template<> void CUtlVector< LogPreview_t, CUtlMemory< LogPreview_t > >::Purge();

// DECOMP: soft
class CUndoGraphEditorModifyKeys : public CUndoElement
{
public:
	CUndoGraphEditorModifyKeys( const char *pDesc, CGraphEditor *pGraphEditor );
	virtual ~CUndoGraphEditorModifyKeys();

	void Capture_720110();

	CGraphEditor				*m_pGraphEditor;	// +0x14
	CUtlVector< LogPreview_t >	m_Previews;		// +0x18
};

class CUndoGraphEditorMoveKeys : public CUndoGraphEditorModifyKeys
{
public:
	CUndoGraphEditorMoveKeys( CGraphEditor *pGraphEditor, float flValueDelta, float flValueScale, float flTimeScale, DmeTime_t timeDelta, DmeTime_t cursorTime, bool bSnapToFrames, bool bUnifiedTangents, bool b43 )
		: CUndoGraphEditorModifyKeys( "CUndoGraphEditorMoveKeys", pGraphEditor )
		, m_flValueDelta( flValueDelta )
		, m_flValueScale( flValueScale )
		, m_flTimeScale( flTimeScale )
		, m_TimeDelta( timeDelta )
		, m_CursorTime( cursorTime )
		, m_bSnapToFrames( bSnapToFrames )
		, m_bUnifiedTangents( bUnifiedTangents )
		, m_bUnk43( b43 )
	{
	}
	virtual void Undo();
	virtual void Redo();

	float						m_flValueDelta;		// +0x2c
	float						m_flValueScale;		// +0x30
	float						m_flTimeScale;		// +0x34
	DmeTime_t					m_TimeDelta;		// +0x38
	DmeTime_t					m_CursorTime;		// +0x3c
	bool						m_bSnapToFrames;	// +0x40
	bool						m_bUnifiedTangents;	// +0x41
	bool						m_bUnk42;			// +0x42
	bool						m_bUnk43;			// +0x43
};

// The previous selection state of one key (0x14 bytes).
struct GraphKeySelection_t
{
	SoftGraphKeyRef_10	m_Key;				// +0x00
	bool				m_bSelected : 1;	// +0x10
	bool				m_bInTangent : 1;
	bool				m_bOutTangent : 1;
};

class CUndoGraphEditorSelectKeys : public CUndoElement
{
public:
	CUndoGraphEditorSelectKeys( CDmeGraphEditorState *pState, int nMode, const CUtlVector< SoftGraphKeyRef_10 > &keys, const CUtlVector< bool > *pInTangents, const CUtlVector< bool > *pOutTangents );
	virtual void Undo();
	virtual void Redo();

	void Capture_722430();

	CDmeGraphEditorState					*m_pState;		// +0x14
	int										m_nMode;		// +0x18
	bool									m_bTangents;	// +0x1c
	CUtlVector< bool >						m_InTangents;	// +0x20
	CUtlVector< bool >						m_OutTangents;	// +0x34
	CUtlVector< SoftGraphKeyRef_10 >		m_Keys;			// +0x48
	CUtlVector< GraphKeySelection_t >		m_OldSelection;	// +0x5c
};
// DECOMP: endsoft

#endif // GRAPHEDITOR_UNDO_VGUI_H
