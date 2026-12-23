// animset lane copy of include/grapheditor_vgui/grapheditor_vgui.h (read-only for this lane), used only by the
// lane grapheditorpanel.cpp through the graphsfm/sfmobjects shims. Changes: CGraphEditorView also declares the
// Portal 2 public/sfmobjects/grapheditorview.h methods the panel calls (hard facts at 0x751c50..0x751d10 were
// accepted from the Portal 2 header, so the SFM view keeps them) plus inline accessors.
// SFM VGUI graph editor (lane grapheditor_vgui): CGraphEditor, CGraphEditorView and the SFM
// CDmeGraphEditorState, reconstructed from stock ifm.dll on top of the Portal 2
// public/sfmobjects/grapheditor*.h declarations (which this header replaces; do not include
// those or include/grapheditor/dmegrapheditorcurve_sfm.h in the same translation unit).
#ifndef GRAPHEDITOR_VGUI_H
#define GRAPHEDITOR_VGUI_H
#pragma once

#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmelog.h"
#include "movieobjects/dmebookmark.h"
#include "movieobjects/dmechannel.h"
#include "tier1/timeutils.h"
#include "datamodel/dmehandle.h"
#include "sfmobjects/loggraph.h"
#include "grapheditor_vgui/dmegrapheditorcurve_vgui.h"
#include "grapheditor/grapheditor_classes.h"

class KeyValues;

enum TangentOperation_t
{
	TANGENTS_FLAT,
	TANGENTS_LINEAR,
	TANGENTS_SPLINE,
	TANGENTS_UNIFIED,
	TANGENTS_ISOMETRIC,
	TANGENTS_STEP,
	TANGENTS_WEIGHTED,
	TANGENTS_UNWEIGHTED,
};

// DECOMP: soft
// A key reference of the graph editor state's selection lists (0x10 bytes). The name is the
// one the animation_qt lane bound (hard facts for its CUtlVector instances, 0xc0f90/0xc3910).
struct SoftGraphKeyRef_10
{
	SoftGraphKeyRef_10() : m_n0( -1 ), m_n4( -1 ), m_n8( -1 ) {}
	SoftGraphKeyRef_10( CDmeGraphEditorCurve *pCurve, int nComponent, int nOrder );	// 0x744010

	CDmeGraphEditorCurve *GetCurve_743f30() const;

	int									m_n0, m_n4, m_n8;	// component, order, index
	CDmeHandle< CDmeGraphEditorCurve >	m_hElement;			// +0xc
};
extern SoftGraphKeyRef_10 g_InvalidGraphKeyRef_effc6c;
// DECOMP: endsoft

//-----------------------------------------------------------------------------
// CDmeGraphEditorState (stock vftable 0xbc1fe8, AllocatedSize 0xf0).
//-----------------------------------------------------------------------------
class CDmeGraphEditorState : public CDmElement
{
	DEFINE_ELEMENT( CDmeGraphEditorState, CDmElement );
public:
	virtual void OnAttributeChanged( CDmAttribute *pAttribute );

	void MakeCurveActive( CDmeGraphEditorCurve *pCurve, LogComponents_t nComponents );
	CDmeBookmark *FindBookmark( DmeTime_t time ) const;
	void RemoveInvalidCurves();

// DECOMP: soft
	void NotifySelectionListeners( int a1, int a2 );
	void Unk_720f00( const CUtlVector< DmElementHandle_t > &list );
	void Unk_720fb0();
	void RemoveSelectionListener( IGraphEditorStateSelectionListener *pListener );
	void AddSelectionListener( IGraphEditorStateSelectionListener *pListener );
	void DeactivateAllCurves_7216b0();
	void RemoveAllCurves_7219e0();
	void Unk_7227b0( const void *pKeys, int nMode );
	void Unk_722aa0( void *a, void *b, void *c, int nMode );
	void Unk_722c00( void *a, void *b, int nMode );
	CDmeGraphEditorCurve *Unk_721c50( const CDmeChannel *pChannel ) const;
	CDmeGraphEditorCurve *FindOrCreateCurve_721a50( CDmeChannel *pChannel, DmeFramerate_t framerate, bool bFlag, const DmeClipStack_t &clipstack );
	void SelectKey_721020( const SoftGraphKeyRef_10 &key, bool bInTangent, bool bOutTangent );
	void DeselectKey_7210f0( const SoftGraphKeyRef_10 &key, bool bInTangent, bool bOutTangent );
	void ToggleKey_721200( const SoftGraphKeyRef_10 &key, bool bInTangent, bool bOutTangent );
	void SelectKey_7217f0( const SoftGraphKeyRef_10 &key, bool bInTangent, bool bOutTangent, SelectionMode_t mode );
	void GetSelectedKeys_721730( CUtlVector< SoftGraphKeyRef_10 > &keys );
	CDmeBookmark *AddBookmark_7213e0( DmeTime_t time, bool bAddToSet );
	CDmeGraphEditorCurve *FindCurveByName_7215e0( const char *pName );
// DECOMP: endsoft

private:
	static void RemoveInvalidCurves( CDmaElementArray< CDmeGraphEditorCurve > &curveList );
public:

	CDmaElementArray< CDmeGraphEditorCurve >	m_CurveList;			// +0x5c "curveList"
	CDmaElementArray< CDmeGraphEditorCurve >	m_ActiveCurveList;		// +0x78 "activeCurveList"
	CDmaElementArray< CDmElement >				m_ActiveControlList;	// +0x94 "activeControlList"
	CDmaElementArray< CDmeBookmark >			m_BookmarkSet;			// +0xb0 "bookmarkSet"
	CDmaVar< bool >								m_bDisplayGrid;			// +0xcc "displayGrid"
	bool										m_bUnkD4;				// +0xd4
	bool										m_bUnkD5;				// +0xd5
	bool										m_bUnkD6;				// +0xd6
	bool										m_bControlsChanged;		// +0xd7 (set when activeControlList changes)
	bool										m_bUnkD8;				// +0xd8
	CUtlVector< IGraphEditorStateSelectionListener * > m_SelectionListeners;	// +0xdc
};

// DECOMP: soft
// The object at CGraphEditor+0x44: per-operation copies of log layer sample data (0x8c-byte entries).
struct GraphEditorSampleEntry_t
{
	char					m_pad0[ 0x18 ];
	CLogLayerSampleData		*m_pSampleData;		// +0x18
	char					m_pad1c[ 0x8c - 0x1c ];
};
struct GraphEditorSampleCache_t
{
	char								m_pad0[ 0x18 ];
	CUtlVector< GraphEditorSampleEntry_t >	m_Entries;	// +0x18
};
// DECOMP: endsoft

//-----------------------------------------------------------------------------
// CGraphEditor (embedded in CGraphEditorPanel at +0x290).
//-----------------------------------------------------------------------------
class CGraphEditor
{
public:
	enum PasteMode_t
	{
		PASTE_MERGE,
		PASTE_INSERT,
		PASTE_OVERWRITE
	};

	enum Operation_t
	{
		OPERATION_NONE,
		OPERATION_MOVE_KEYS,
		OPERATION_SCALE_KEYS,
		OPERATION_SET_KEYS,
		OPERATION_BLEND_KEYS,
		OPERATION_COUNT,
	};

	CGraphEditor();
	~CGraphEditor();

	void SetOperationMode( Operation_t mode );
	void UpdateActiveCurvesFromChannels( const CUtlVector< CDmeChannel * > &channelList );
	void FinalizeChanges();
	int GetNumActiveCurves() const;

	void StartOperation();
	void FinishOperation();
	void AbortOperation();
	bool ModifyTangents( TangentOperation_t operation, float flUnitsPerSecond, bool bUpdateLog );
	CDmaElementArray< CDmeBookmark > *GetBookmarkSet();
	bool IsOffsetModeEnabled() const;
	void EnableOffsetMode( bool bEnable );
	void SetClipstack( const DmeClipStack_t &clipStack );
	bool IsDragging() const;

// DECOMP: soft
	bool IsAddingKeysStepped() const;
	bool Unk_71c160();
	LogComponents_t Unk_71bc10( const CDmeChannel *pChannel );
	void Unk_71bc40( CDmeGraphEditorCurve *pCurve, int nComponent, float *pMin, float *pMax );
	void Unk_71bce0( const CUtlVector< DmElementHandle_t > &list );
	void SelectKeys( const void *pKeys, int nMode );
	void SelectKeyTangents( void *a, void *b, void *c, int nMode );
	void SelectCurveComponents( void *a, void *b, int nMode );
	void RemoveEventListener( IGraphEditorEventListener *pListener );
	void Unk_71c550( DmeTime_t startTime, DmeTime_t endTime );
	void Unk_71c5f0( bool bEnable, DmeTime_t startTime, DmeTime_t endTime );
	void AddEventListener( IGraphEditorEventListener *pListener );
	void AddKeysAtTime_71e130( DmeTime_t time );
	void AddKeys_71e1e0( DmeTime_t globalTime );
	void AddKeysAtBookmark_71e240( CDmeBookmark *pBookmark );
	void Unk_71df40();
	void Unk_71ce50();
	void Unk_71ef10( int a1 );
	void Unk_71f720();
	bool SetKeyValues_71bf20( const CDmeChannel *pChannel, DmeTime_t time, const float *pValues, int nValues );
	void GetActiveCurves_71d4e0( CUtlVector< CDmeGraphEditorCurve * > &curves );
	void GetSelectedKeysByCurve_71e6c0( CUtlVector< CUtlVector< SoftGraphKeyRef_10 > > &keys, bool bFlag );
	void UpdateSelectedKeys_71ee10();
	void PasteCurveKeys_71db40( KeyValues *pKey, CDmeGraphEditorCurve *pCurve, int nComponent, int a1, int a2, int a3, int a4 );
	void PasteCurve_71e540( KeyValues *pKeyValues, CDmeGraphEditorCurve *pCurve, int a1, int a2, int a3, int a4 );
	void Unk_71d2a0();
	void FireEvents_71e020();
	bool Unk_71e3b0();
	void SetActiveChannels_71d620( const CUtlVector< CDmeChannel * > &channels, const CUtlVector< LogComponents_t > &components, DmeTime_t startTime, DmeTime_t endTime, bool bFlag, bool bClearFlag );
	bool HaveDifferentKeyTimes_71e260();
	bool SetKeyValueFromString_71f2f0( const char *pString );
	CDmeGraphEditorState *GetState_71ba60() const;	// 0x71ba60 (folded)
	bool ComputeTimeSelection_71c1e0( DmeTime_t *pTimes );
	void ScaleSelectedKeys_7207e0( float flTimeScale, float flValueScale, DmeTime_t cursorTime, float flCursorValue, bool bEditLayerUndoable, bool bStepped );
	SoftGraphKeyRef_10 GetCrosshairKey_71fe70( DmeTime_t *pTime );
	void MoveSelectedKeys_720560( DmeTime_t timeDelta, float flValueDelta, float flValueScale, float flTimeScale, DmeTime_t cursorTime, bool bSnapToFrames, bool bUnifiedTangents, bool bEditLayerUndoable, bool b4 );
// DECOMP: endsoft

	CDmeGraphEditorState			*m_pState;				// +0x00
	DmeFramerate_t					m_framerate;			// +0x04
	DmeClipStack_t					m_clipstack;			// +0x08
	bool							m_bBuildingBookmarks;	// +0x38
	bool							m_bStartOperation;		// +0x39
	bool							m_bOffsetMode;			// +0x3a
	bool							m_bAddKeysStepped;		// +0x3b
	int								m_nUnk3c;				// +0x3c
	Operation_t						m_OperationMode;		// +0x40
	GraphEditorSampleCache_t		*m_pSampleCache;		// +0x44
	CUtlVector< IGraphEditorEventListener * > m_Listeners;	// +0x48
	int								m_nUnk5c;				// +0x5c

private:
	struct OperationEntry_t
	{
		int				mode;
		char			name[ 32 ];
	};
	static const OperationEntry_t	sm_OperationTable[];
	static const OperationEntry_t	sm_TangentOperationTable[];
};

//-----------------------------------------------------------------------------
// CGraphEditorView (embedded in CGraphEditorPanel at +0x2f0); layout of the Portal 2
// public/sfmobjects/grapheditorview.h.
//-----------------------------------------------------------------------------
typedef void (*FnSetHeadTime )( DmeTime_t newTime, void *pData );
typedef void (*FnMoveHead )( int nPixels, void *pData );
typedef void (*FnScaleAboutHead )( float flScaleFactor, void *pData );
typedef void (*FnSetTimeSelection)( DmeTime_t times[ TS_TIME_COUNT ], void *pData );

enum GraphOperationType_t
{
	GRAPH_OPERATION_NONE,
	GRAPH_OPERATION_SELECT,
	GRAPH_OPERATION_ZOOM,
	GRAPH_OPERATION_PAN,
	GRAPH_OPERATION_DRAG_KEYS,
	GRAPH_OPERATION_SCALE_KEYS,
};

class CGraphEditorView
{
public:
	enum AxisMode_t
	{
		AXIS_MODE_XY,
		AXIS_MODE_SELECT,
		AXIS_MODE_X,
		AXIS_MODE_Y
	};

	struct Point_t
	{
		Point_t() { x = 0; y = 0; }
		Point_t( int xVal, int yVal ) { x = xVal; y = yVal; }
		int	x;
		int y;
	};

	CGraphEditorView( CGraphEditor &graphEditor );
	void ApplyVerticalScale( int delta, int nCursorPosY );

	// SFM: Portal 2 methods still present in stock (animset lane addition)
	void SetCallbacks( FnSetHeadTime pfnSetHeadTime, FnMoveHead pfnSetMoveTime, FnScaleAboutHead pfnScaleAboutHead, FnSetTimeSelection pfnSetTimeSelection, void *pData );
	void SetGraphDisplayBounds( int x, int y, int width, int height );
	void SetGraphTimeRange( DmeTime_t minTime, DmeTime_t maxTime );
	void SetActiveTimeRange( DmeTime_t startTime, DmeTime_t endTime );
	void SetScreenPosition( int x, int y );
	void SetVerticalRange( float minValue, float maxValue );
	void DrawBackground( DmeFramerate_t frame, bool bDisplayFrames, bool bFrameSnap, const DmeClipStack_t &shotToRoot );	// 0x755bf0 (Draw_755bf0 in grapheditor_vgui)
	bool IsPointInGraphArea( int x, int y ) const;
	void FinishOperation();		// 0x757d30 (called after UpdateOperation( ..., true ) by CGraphEditorPanel::UpdateOperation 0x24ae90)
	bool UpdateOperation( int nCursorPosX, int nCursorPosY, bool bCtrlDown, bool bAltDown, bool bShiftDown, bool bFrameSnap, DmeTime_t currentTime, SelectionMode_t selectionMode, bool bFinal );	// 0x755af0 (9 args)
	GraphOperationType_t	GetCurrentOperation() const	{ return m_CurrentOperation;	}
	AxisMode_t				GetAxisMode() const			{ return m_AxisMode;			}
	const Rect_t			&GetArea() const			{ return m_GraphArea;			}
	CLogGraph				&GetLogGraph()				{ return m_LogGraph;			}

// DECOMP: soft
	bool StartOperation( GraphOperationType_t operationType, AxisMode_t axisMode );
	void Draw_755bf0( DmeTime_t a1, int a2, int a3, int a4 );
	void GetKeysInRect_7564e0( CDmeGraphEditorCurve *pCurve, const Rect_t &rect, CUtlVector< SoftGraphKeyRef_10 > &keys ) const;
	void DrawSelection_7568d0() const;
	void DrawCurves_756000();
	void DrawCursorLabels_755d30( DmeTime_t time, DmeFramerate_t framerate, bool bWholeFrames, bool bFrames, const DmeClipStack_t &clipstack, CDmeClip *pShot );
	bool UpdateKeyManipulation_751a60( bool bAxisLock, bool bSnapToFrames, bool bUnifiedTangents, GraphOperationType_t operationType, bool bFinal );
	void SelectKeysInRectangle_757aa0( const Rect_t &rect, SelectionMode_t selectionMode );
	void FindKeyTangentsInRectangle_756b30( const Rect_t &rect, CUtlVector< SoftGraphKeyRef_10 > &keyList, CUtlVector< bool > &inTangents, CUtlVector< bool > &outTangents ) const;
	template < typename T > void IsLogInRectangle_Soft( const Rect_t &rect, CDmeGraphEditorCurve *pCurve, CDmeTypedLog< T > *pLog, const DmeClipStack_t &clipstack, LogComponents_t &nComponentFlags ) const;
	void FindCurveComponentsInRectangle_756240( const Rect_t &rect, CDmeGraphEditorCurve *pCurve, LogComponents_t &nComponentFlags ) const;
	void ComputeSelectionRectangle( const Point_t &startPoint, const Point_t &endPoint, Rect_t &selectionRect ) const;
	void FindCurvesAtPosition_756ae0( int nPosX, int nPosY, CUtlVector< CDmeGraphEditorCurve * > &curveList, CUtlVector< LogComponents_t > &componentFlags ) const;
	void FindCurvesInRectangle_7566e0( const Rect_t &rect, CUtlVector< CDmeGraphEditorCurve * > &curveList, CUtlVector< LogComponents_t > &componentFlags ) const;
	// SFM: ComputeSelectionBounds takes the shot range and a flag (0x7570a0, called by FrameSelection 0x24b160 +0xaa)
	bool ComputeSelectionBounds_7570a0( DmeTime_t &minTime, DmeTime_t &maxTime, float &minValue, float &maxValue, DmeTime_t shotStart, DmeTime_t shotEnd, bool bFlag );
// DECOMP: endsoft

private:
	bool UpdateAxisMode( bool bAxisLock );
	void UpdateZoom( bool bAxisLock );

public:
	CGraphEditor			&m_GraphEditor;				// +0x00
	CLogGraph				m_LogGraph;					// +0x04
	GraphOperationType_t	m_CurrentOperation;			// +0x84
	AxisMode_t				m_AxisMode;					// +0x88
	bool					m_bUnifiedTangents;			// +0x8c
	SelectionMode_t			m_SelectionMode;			// +0x90
	Rect_t					m_SelectionRect;			// +0x94
	Rect_t					m_GraphArea;				// +0xa4
	float					m_flVerticalScale;			// +0xb4
	DmeTime_t				m_ActiveStartTime;			// +0xb8
	DmeTime_t				m_ActiveEndTime;			// +0xbc
	DmeTime_t				m_StartDocTime;				// +0xc0
	DmeTime_t				m_CurrentDocTime;			// +0xc4
	Point_t					m_CursorPos;				// +0xc8
	Point_t					m_CursorDelta;				// +0xd0
	Point_t					m_StartCursorPos;			// +0xd8
	FnSetHeadTime			m_pfnSetHeadTime;			// +0xe0
	FnMoveHead				m_pfnMoveHead;				// +0xe4
	FnScaleAboutHead		m_pfnScaleAboutHead;		// +0xe8
	FnSetTimeSelection		m_pfnSetTimeSelection;		// +0xec
	void					*m_pCallbackData;			// +0xf0
};

// DECOMP: soft
class IMesh;
// SFM CLogGraph methods that the Portal 2 loggraph.h does not declare (called on CGraphEditorView::m_LogGraph).
class SoftLogGraph_SFM : public CLogGraph
{
public:
	void DrawBackground_7587f0( bool bDrawGrid, DmeTime_t *pTime, int a2, int a4 );
	void DrawCrosshair_758410( int x, int y ) const;
	int GetPixelForTime_757f60( DmeTime_t time ) const;
	int GetPixelForValue_758030( float flValue, float flMin, float flMax ) const;
	void DrawKeysSelectionPreview_75b960( CUtlVector< SoftGraphKeyRef_10 > &keys, const DmeClipStack_t &clipstack, SelectionMode_t mode, bool bStepped ) const;
	void DrawLog_75ebc0( CDmeLog *pLog, const DmeClipStack_t &clipstack, LogComponents_t nComponents, DmeTime_t startTime, DmeTime_t endTime, const Color *pColor, const float *pMinValues, const float *pMaxValues, IMesh *pMesh );
	void DrawGraphCurve_75ee20( CDmeGraphEditorCurve *pCurve, const DmeClipStack_t &clipstack, bool bNormalized );
	void DrawText_7591a0( int x, int y, const wchar_t *pText ) const;
	void ComputeKeyPositionTangents_75b720( const CGraphCurveKey &key, const DmeClipStack_t &clipstack, Vector &vPos, Vector &vInPos, Vector &vOutPos, float flMin, float flMax, bool bFlag ) const;
	void GetKeyRect_758490( float flValue, DmeTime_t time, float flMin, float flMax, Rect_t *pRect ) const;
};
int BookmarkTimeSortFunc_720c70( CDmeBookmark * const *ppBookmark1, CDmeBookmark * const *ppBookmark2 );
int ParseValueOperation_71bac0( const char *pString, float *pValue );
// DECOMP: endsoft

#endif // GRAPHEDITOR_VGUI_H
