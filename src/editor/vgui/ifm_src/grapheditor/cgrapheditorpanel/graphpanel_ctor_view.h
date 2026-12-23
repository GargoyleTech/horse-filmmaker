// bigfn/0x24da70: full CGraphEditorPanel class view for the SFM constructor (stock 0x24da70).
// The animset lane header (ifm_sfm/animset/grapheditorpanel.h, read-only here) predates the SFM message map
// (10 MESSAGE_FUNCs incl. GraphEditorToggleOutliner/SetAddKeyMode) and keybinding map (reevaluate, removeKeys),
// whose empty registration members decide where the data starts (m_pOwner at +0x278).  Do not include both.
#ifndef GRAPHPANEL_CTOR_VIEW_H
#define GRAPHPANEL_CTOR_VIEW_H
#pragma once

#include "grapheditortoolbar.h"
#include "ipreviewchangedlistener.h"
#include "sfmobjects/grapheditor.h"
#include "sfmobjects/grapheditorview.h"
#include "vgui_controls/editablepanel.h"
#include "sfmobjects/loggraph.h"
#include "dme_controls/BaseAnimationSetEditorController.h"

struct LogPreview_t;
class CDmeGraphEditorState;
class CClipEditorTimelinePage;
class CMovieDoc;
class CGraphEditorOutliner;

class CGraphEditorPanel : public vgui::EditablePanel, public IAnimationSetControlSelectionChangedListener, public IOverrideParentChangedListener, public IGraphEditorEventListener
{
	DECLARE_CLASS_SIMPLE( CGraphEditorPanel, vgui::EditablePanel );

	enum ButtonIdentifer_t
	{
		BUTTON_MODE_SELECT,
		BUTTON_MODE_MOVE,
		BUTTON_MODE_SCALE,
		BUTTON_MODE_ZOOM,
		BUTTON_MODE_PAN,
		BUTTON_TANGENTS_LINEAR,
		BUTTON_TANGENTS_FLAT,
		BUTTON_TANGENTS_SPLINE,
		BUTTON_TANGENTS_UNIFIED,
		BUTTON_TANGENTS_ISOMETRIC,
		BUTTON_TANGENTS_STEP,
		BUTTON_TANGENTS_WEIGHTED,
		BUTTON_TANGENTS_UNWEIGHTED,
		BUTTON_OFFSET_TOGGLE,
		BUTTON_AUTOFRAME_TOGGLE,
		BUTTON_NORMALIZE_TOGGLE,
		BUTTON_NEWKEY_MODE,
	};

	enum ButtonGroup_t
	{
		BUTTON_GROUP_NONE = -1,
		BUTTON_GROUP_MODE = 0,
	};

public:
	CGraphEditorPanel( vgui::Panel *pParent, const char *pPanelName, CClipEditorTimelinePage *pOwner );
	~CGraphEditorPanel();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PerformLayout();
	virtual void PaintBackground();
	virtual void Paint();
	virtual vgui::HCursor GetCursor();
	virtual void SetVisible( bool bVisible );
	virtual void OnThink();
	virtual void OnMousePressed( vgui::MouseCode button );
	virtual void OnMouseReleased( vgui::MouseCode button );
	virtual void OnMouseDoublePressed( vgui::MouseCode button );
	virtual void OnMouseCaptureLost();
	virtual void OnMouseWheeled( int delta );
	virtual void OnCursorMoved( int x, int y );
	virtual void OnControlSelectionChanged();
	virtual void OnOverrideParentChanged( CDmeDag *pChildDag );

	static void SetHeadTime( DmeTime_t newTime, void *pTimelinePage );
	static void MoveHeadLocation( int nDelta, void *pTimelinePage );
	static void ScaleTimeAboutHead( float flScaleFactor, void *pTimelinePage );
	static void SetTimeSelection( DmeTime_t times[ TS_TIME_COUNT ], void *pTimelinePage );
	static void OnToolbarButtonPress( int nButtonId, bool bDown, void *pData );

private:
	int GetButtonForOperationType( GraphOperationType_t operationType ) const
	{
		switch ( operationType )
		{
		case GRAPH_OPERATION_SELECT:		return BUTTON_MODE_SELECT;
		case GRAPH_OPERATION_ZOOM:			return BUTTON_MODE_ZOOM;
		case GRAPH_OPERATION_PAN:			return BUTTON_MODE_PAN;
		case GRAPH_OPERATION_DRAG_KEYS:		return BUTTON_MODE_MOVE;
		case GRAPH_OPERATION_SCALE_KEYS:	return BUTTON_MODE_SCALE;
		}
		return -1;
	}
	void SetPrimaryOperation( GraphOperationType_t operationType )
	{
		m_PrimaryOperationType = operationType;
		int nButtonId = GetButtonForOperationType( operationType );
		if ( nButtonId >= 0 )
		{
			m_pToolbar->SetButtonPressed( nButtonId, true );
		}
	}

// DECOMP: soft
	virtual void Slot2_1f3e50( int a1 );
	virtual void Slot3_1f3e50( int a1 );
	virtual void Slot4_6d6c60();
// DECOMP: endsoft

	MESSAGE_FUNC( OnCut, "OnCut" );
	MESSAGE_FUNC( OnCopy, "OnCopy" );
	MESSAGE_FUNC( OnPaste, "OnPaste" );
	MESSAGE_FUNC_PARAMS( OnDocumentChanged, "DocumentChanged", data );
	MESSAGE_FUNC( OnToggleToolbar, "GraphEditorToggleToolbar" );
	MESSAGE_FUNC( OnToggleOutliner, "GraphEditorToggleOutliner" );
	MESSAGE_FUNC( OnToggleEditPreview, "GraphEditorToggleEditPreview" );
	MESSAGE_FUNC( OnTogglePasteConnect, "GraphEditorTogglePasteConnect" );
	MESSAGE_FUNC_PARAMS( OnSetPasteMode, "GraphEditorSetPasteMode", params );
	MESSAGE_FUNC_PARAMS( OnSetAddKeyMode, "GraphEditorSetAddKeyMode", params );

	KEYBINDING_FUNC( modeSelect,			KEY_Q, 				0, OnKBModeSelect,			"#graphEditor_ModeSelect_help",			0 );
	KEYBINDING_FUNC( modeDrag,				KEY_W, 				0, OnKBModeDrag,			"#graphEditor_ModeDrag_help",			0 );
	KEYBINDING_FUNC( modePan,				KEY_E, 				0, OnKBModePan,				"#graphEditor_ModePan_help",			0 );
	KEYBINDING_FUNC( modeScale,				KEY_R, 				0, OnKBModeScale,			"#graphEditor_ModeScale_help",			0 );
	KEYBINDING_FUNC( modeZoom,				KEY_T, 				0, OnKBModeZoom,			"#graphEditor_ModeZoom_help",			0 );

	KEYBINDING_FUNC( linearTangents,		KEY_1,				0, OnKBTangentsLinear,		"#graphEditor_TangentsLinear_help",		0 );
	KEYBINDING_FUNC( flatTangents,			KEY_2, 				0, OnKBTangentsFlat,		"#graphEditor_TangentsFlat_help",		0 );
	KEYBINDING_FUNC( splineTangents,		KEY_3,				0, OnKBTangentsSpline,		"#graphEditor_TangentsSpline_help",		0 );
	KEYBINDING_FUNC( stepTangents,			KEY_4,				0, OnKBTangentsStep,		"#graphEditor_TangentsStep_help",		0 );
	KEYBINDING_FUNC( unifiedTangents,		KEY_5,				0, OnKBTangentsUnified,		"#graphEditor_TangentsUnified_help",	0 );
	KEYBINDING_FUNC( isoTangents,			KEY_6,				0, OnKBTangentsIso,			"#graphEditor_TangentsIso_help",		0 );
	KEYBINDING_FUNC( weightedTangents,		KEY_7,				0, OnKBTangentsWeighted,    "#graphEditor_TangentsWeighed_help",	0 );
	KEYBINDING_FUNC( unweightedTangents,	KEY_8,				0, OnKBTangentsUnweighted,	"#graphEditor_TangentsUnweighted_help", 0 );

	KEYBINDING_FUNC( linearTangentsFree,	KEY_1, vgui::MODIFIER_CONTROL, OnKBTangentsLinearFree,	"#graphEditor_TangentsLinear_help",		0 );
	KEYBINDING_FUNC( flatTangentsFree,		KEY_2, vgui::MODIFIER_CONTROL, OnKBTangentsFlatFree,	"#graphEditor_TangentsFlat_help",		0 );
	KEYBINDING_FUNC( splineTangentsFree,	KEY_3, vgui::MODIFIER_CONTROL, OnKBTangentsSplineFree,	"#graphEditor_TangentsSpline_help",		0 );
	KEYBINDING_FUNC( stepTangentsFree,		KEY_4, vgui::MODIFIER_CONTROL, OnKBTangentsStepFree,	"#graphEditor_TangentsStep_help",		0 );
	KEYBINDING_FUNC( unifiedTangentsFree,	KEY_5, vgui::MODIFIER_CONTROL, OnKBTangentsUnifiedFree,	"#graphEditor_TangentsUnified_help",	0 );
	KEYBINDING_FUNC( isoTangentsFree,		KEY_6, vgui::MODIFIER_CONTROL, OnKBTangentsIsoFree,		"#graphEditor_TangentsIso_help",		0 );

	KEYBINDING_FUNC( reevaluate,			KEY_ENTER,			0, OnKBReEvaluate,			"#graphEditor_ReEvaluate",				0 );
	KEYBINDING_FUNC( frameSelection,		KEY_F, 				0, OnKBFrameSelection,		"#graphEditor_FrameSelection_help",		0 );
	KEYBINDING_FUNC( deleteKeys,			KEY_DELETE,			0, OnKBDeleteKeys,			"#graphEditor_DeleteKeys_help",			0 );
	KEYBINDING_ADDBINDING( deleteKeys,		KEY_PAD_DECIMAL,	0 );
	KEYBINDING_FUNC( removeKeys,			KEY_DELETE,			vgui::MODIFIER_ALT, OnKBRemoveKeys,	"#graphEditor_RemoveKeys_help",	0 );
	KEYBINDING_ADDBINDING( removeKeys,		KEY_PAD_DECIMAL,	vgui::MODIFIER_ALT );

	KEYBINDING_FUNC( bookmarkHead,			KEY_M, 0, OnKBAddBookmarkAtHead, "#add_bookmark_at_head_help",	0 );

	CClipEditorTimelinePage		*m_pOwner;					// +0x278
	CMovieDoc					*m_pDoc;					// +0x27c
	CDmeFilmClip				*m_pCurrentShot;			// +0x280
	CGraphEditorToolbar			*m_pToolbar;				// +0x284
	CGraphEditorOutliner		*m_pOutliner;				// +0x288
	int							m_nUnk28c;					// +0x28c
	CGraphEditor				m_GraphEditor;				// +0x290
	CGraphEditorView			m_GraphEditorView;			// +0x2f0

	DmeTime_t					m_MinTime;					// +0x3e4
	DmeTime_t					m_MaxTime;					// +0x3e8
	DmeClipStack_t				m_clipstack;				// +0x3f0

	GraphOperationType_t		m_PrimaryOperationType;		// +0x420
	SelectionMode_t				m_SelectionMode;			// +0x424
	vgui::MouseCode				m_OperationButton;			// +0x428
	bool						m_bOpRequiresAlt;			// +0x42c
	bool						m_bOpRequiresCtrl;			// +0x42d
	bool						m_bOpRequiresShift;			// +0x42e
	bool						m_bShowToolbar;				// +0x42f
	bool						m_bShowOutliner;			// +0x430
	bool						m_bEditPreview;				// +0x431
	bool						m_bPasteConnect;			// +0x432
	CGraphEditor::PasteMode_t	m_PasteMode;				// +0x434
	int							m_nPreviewPosX;				// +0x438
	char						m_szPendingKeyTime[ 0x40 ];		// +0x43c
	char						m_szPendingKeyValue[ 0x40 ];	// +0x47c

	vgui::HCursor				m_hZoomCursor;
	vgui::HCursor				m_hZoomHorizontalCursor;
	vgui::HCursor				m_hZoomVerticalCursor;
	vgui::HCursor				m_hSelectAddCursor;
	vgui::HCursor				m_hSelectRemoveCursor;
	vgui::HCursor				m_hSelectToggleCursor;
	vgui::HCursor				m_hPanCursor;
	vgui::HCursor				m_hPanHorizontalCursor;
	vgui::HCursor				m_hPanVerticalCursor;
	vgui::HCursor				m_hScaleCursor;
	vgui::HCursor				m_hScaleHorizontalCursor;
	vgui::HCursor				m_hScaleVerticalCursor;

	CUtlVector< int >			m_SFMVec_4ec;
	CUtlVector< int >			m_SFMVec_500;
};

// DECOMP: soft
// The panel at +0x288 (alloc 0x29c, ctor 0x249f90 takes the graph panel and a name).
class CGraphEditorOutliner : public vgui::EditablePanel
{
public:
	CGraphEditorOutliner( CGraphEditorPanel *pParent, const char *pName );
	char	m_pad[ 0x261 - 0x244 ];
	bool	m_bAutoFrame;							// +0x261
	char	m_pad262[ 0x29c - 0x262 ];
};

class CGraphEditorToolbarCtor_Soft : public CGraphEditorToolbar
{
public:
	// 0x2506e0: AddButtonGroup + AddButtonMode( id, 0, image, tip ) + SetButtonMode( id, 0 )
	void AddButton_2506e0( const char *pName, int nButtonId, int nGroup, bool bToggle, FnGraphToolbarButtonPress pfnCallback, void *pData, const char *pImage, const char *pToolTipText );
};
// DECOMP: endsoft

#endif
