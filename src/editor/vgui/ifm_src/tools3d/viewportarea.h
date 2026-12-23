//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef VIEWPORTAREA_H
#define VIEWPORTAREA_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"
#include "tier1/UtlVector.h"
#include "ipreviewchangedlistener.h"
#include "datamodel/dmehandle.h"
#include "dmetransformpath.h"
#include "dme_controls/BaseAnimationSetEditor.h"

class KeyValues;
class CBase3DViewportTool;
class CDmeClip;
class C3DCameraTool;
class C3DMoveTransformTool;
class CMovieDoc;
class CDmeFilmClip;
class CDmeTransform;
class CDmeChannel;
class CDmeDag;
struct LogPreview_t;
class CDmeTransformPath;
class CDmeTransformControl;
class CDmeRigBaseConstraintOperator;
class CDmePuppet;

enum TransformPathDuration_t
{
	TPD_TIME_SELECTION,
	TPD_SHOT_TIMEFRAME,
};

class CDmeCamera;
// SFM: saved work-camera state item (0x90 bytes: ctor 0x3180b0 preallocates 10 * 0x90 = 0x5a0); written by Unk_314ec0
// DECOMP: soft
struct SFMSavedCamera_t
{
	Vector		m_vecPosition;				// +0x00  (MatrixAngles / QuaternionMatrix: 0x314ec0 / 0x315060)
	Quaternion	m_qOrientation;				// +0x0c
	float		m_flFOVx;					// +0x1c
	bool		m_bOrtho;					// +0x20  CDmeCamera ortho vars from here on
	Vector		m_vecLookAt[ 6 ];			// +0x24  (AXIS_COUNT)
	float		m_flScale[ 6 ];				// +0x6c
	float		m_flDistance;				// +0x84
	int			m_nAxis;					// +0x88
	bool		m_bWasBehindFrustum;		// +0x8c
};
// DECOMP: endsoft
// SFM: render listener interface (RTTI .?AVIRenderListener@@, vftable 0xa8a4c4: 9 pure slots); the IFM tool
// keeps a list of them (ctor 0x3180b0 registers &IRenderListener through 0x2c97f0). Names unknown.
#ifndef TOOLS3D_IRENDERLISTENER
#define TOOLS3D_IRENDERLISTENER
// DECOMP: soft
class IRenderListener
{
public:
	virtual int			Slot0_0a2b20() = 0;
	virtual int			Slot1_317640() = 0;	// SFM: returns 0 / 1 / 2 (CViewPortArea 0x317640)
	virtual CDmeCamera	*Slot2_3151c0() = 0;
	virtual void		Slot3_3136c0() = 0;
	virtual void		Slot4_316bf0() = 0;
	virtual void		Render3DOverlay() = 0;	// SFM: slot 5; CViewPortArea's override is 0x314330 (donor Render3DOverlay body)
	virtual void		Slot6_3136d0( int nFrame, int nFrameCount ) = 0;
	virtual void		Slot7_313880( const VMatrix &mat ) = 0;
	virtual VMatrix		&Slot8_313890() = 0;
};
// DECOMP: endsoft
#endif

//-----------------------------------------------------------------------------
//
// the actual renderable area
//
//-----------------------------------------------------------------------------
// SFM: 4th base IRenderListener at +0x24c (ctor 0x3180b0)
class CViewPortArea : public vgui::EditablePanel, public IPreviewChangedListener, public IAnimationSetControlSelectionChangedListener, public IRenderListener
{
	DECLARE_CLASS_SIMPLE( CViewPortArea, vgui::EditablePanel );

public:
	enum
	{
		TOOL_CAMERA = 0,
		TOOL_TRANSFORM,

		TOOL_COUNT,
	};

	CViewPortArea( vgui::Panel *parent, const char *panelName, bool bFullScreen );
	// SFM: the depth-plane flag moved from CMovieDoc to the viewport (0x313750: stores byte +0x3ea, then
	// calls IRenderListener slot 3); called by CIFMTransformManipulator::AbortDrag 0x30e250 +0xc7. Name inferred.
	// DECOMP: soft=CViewPortArea::SetShowTransformManipulatorDepthPlane
	void SetShowTransformManipulatorDepthPlane( bool bShow );
	// SFM: stores the work camera state into the saved-camera entry at index +0x44c (0x314ec0, 0x90-byte items at
	// +0x438); called after ortho zoom changes (0x2f82e0 +0x107). Name unknown.
	// DECOMP: soft
	void Unk_314ec0();
	// DECOMP: endsoft
	// SFM: the current camera / light lookup lives on the viewport (0x315240; CameraHelper::ContinueRecording
	// 0x2fb910 +0x70 calls it on GetArea()). Name inferred from the donor CMovieDoc method it replaces.
	// DECOMP: soft=CViewPortArea::GetCurrentCameraOrLight
	CDmeDag *GetCurrentCameraOrLight( CDmAttribute *&pFOVXAttr, CDmAttribute *&pFOVYAttr );
	// SFM: no-arg form at 0x3151f0 (CameraHelper::GetAbsCameraTransform, inlined in ComputeOrbitDistance 0x2f57f0 +0x83)
	CDmeDag *GetCurrentCameraOrLight();
	virtual ~CViewPortArea();

	virtual void PerformLayout();
	virtual void PaintBackground();
	virtual void GetEngineBounds( int& x, int& y, int& w, int& h );
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	virtual void OnPanelDropped( CUtlVector< KeyValues * >& msglist );
	virtual bool IsDroppable( CUtlVector< KeyValues * >& msglist );

	virtual void OnThink();

	// SFM: now the IRenderListener slot 5 override (vftable 0xaf4abc -> 0x314330)
	virtual void Render3DOverlay();

	// input messages
//	virtual void OnMouseDoublePressed( vgui::MouseCode code );
//	virtual void OnMousePressed(vgui::MouseCode code);
//	virtual void OnMouseReleased(vgui::MouseCode code);
//	virtual void OnMouseWheeled(int delta);
//	virtual void OnKeyCodeTyped(vgui::KeyCode code);

	CMovieDoc	*GetDocument();

	void OnActivateTool( int index );
	void ActivateToolForRecordingState( RecordingState_t state );

	MESSAGE_FUNC_PARAMS( OnDocumentChanged, "DocumentChanged", data );

	CUtlVector< CBase3DViewportTool * >& GetTools();

	// IPreviewChangedListener
	virtual void OnPreviewChanged( EPreviewChangeType eChangeType, char const *pchReason );

	// IAnimationSetControlSelectionChangedListener
	virtual void OnControlSelectionChanged();
	virtual void OnRebuildControlHierarchy();

	const Vector &GetPivotPointWorldSpace() const;
	void	SetPivotPointWorldSpace( const Vector& point );
	bool	IsPivotOffset();

	void		AlterContextMenu( vgui::Menu *pMenu, bool pathMenu );
	void		SetUpdatingCamera( bool bUpdating );
	void		SetSelectingTransforms( bool bSelecting );

	void		SetHidePathsWhenUpdatingCamera( bool bState );
	bool		ShouldHidePathsWhenUpdatingCamera() const;

	// Set to false to use "fps" based resampling
	void		SetUseKeyTimes( bool bState );
	bool		IsUsingKeyTimes() const;

	void		SetPathFramesPerSecond( float flFPS );
	float		GetPathFramesPerSecond() const;

	void		SetPlotPointWorldSpace( CDmElement *pControl, const Vector &vecWorldPos );

	void		GetPlotPointLabel( char *buf, size_t bufsize );

	void		SetOrthoCamera();
	bool		IsOrtho() const;
	void		ClearOrthoCamera();
	CDmeCamera	*GetWorkCamera();

	bool		IsActiveToolBeingManipulated() const;
	bool		IsTransformBeingManipulated() const;
	void		SetPivotToPlotPoint();

	bool		ShowTransformLabels() const;
	void		SetShowTransformLabels( bool bShow );

	bool		ShowTransformLocators() const;
	void		SetShowTransformLocators( bool bShow );

	bool		ShowTransformPath() const;
	void		SetShowTransformPath( bool bShow );

	bool		ShowPathBumpers() const;
	void		SetShowPathBumpers( bool bShow );


	void		SetMouseWaving( bool bWaving );
	bool		IsMouseWaving() const;

	void		SetDoingRunningTimeSelection( bool bSelecting );
	bool		IsDoingRunningTimeSelection() const;

	bool		ShowBookmarks() const;
	void		SetShowBookmarks( bool bShow );

	TransformPathDuration_t GetTransformPathDuration() const;
	void		SetTransformPathDuration( TransformPathDuration_t duration );

	bool		IsPlotPointRelativeToWorkCamera() const;
	void		SetPlotPointRelativeToWorkCamera( bool bRelative );

	bool		IsPlotPointShowingPulse() const;
	void		SetPlotPointShowingPulse( bool bUsePulse );

	CDmePuppet	*FindPuppetUnderCursor(  CUtlVector< CDmeDag *> *pSelectionList = NULL );

	// SFM: two new virtuals before IsHandlingMouseDoublePressed (vftable 0xaf4afc slots 260/261: step the saved
	// camera index +0x44c by -1 / +1 through 0x315060; IsHandlingMouseDoublePressed is slot 262, CameraHelper::
	// OnMouseDoublePressed 0x2fc210 +0x16 calls [vt+0x418])
	// SFM: they are keybinding functions: ctor 0x3180b0 chains the keybinding map (0x317aa0, DECLARE_CLASS_SIMPLE) and
	// registers "prev_work_camera" (KEY_PAGEUP) / "next_work_camera" (KEY_PAGEDOWN) through KB_AddToMap 0x3179e0
	// with the vcall thunks for slots 260 / 261. Function names unknown.
	KEYBINDING_FUNC( prev_work_camera, KEY_PAGEUP, 0, Slot260_3170e0, "#prev_work_camera", 0 );
	KEYBINDING_FUNC( next_work_camera, KEY_PAGEDOWN, 0, Slot261_3170f0, "#next_work_camera", 0 );
	virtual bool		IsHandlingMouseDoublePressed();

	void		UpdatePathPoints();

protected:

	void		UpdatePivotAndPlotPoint();
	void		PaintTransformPath();
	void		CheckForTimeChange();
	void		UpdateControlPivot();
	void		ResetControlPivot();
	void		UpdateWorldSpacePivotFromControl();

	void AddTool( CBase3DViewportTool *tool );
	CBase3DViewportTool *GetActiveTool();
	const CBase3DViewportTool *GetActiveTool() const;

//	virtual vgui::HCursor	GetCursor();

	// Paints the clip text
	// SFM: PaintText (0x3184d0) takes five args: PaintClipText 0x318850 pushes ( text, color, 0 | 2, 1, 1 | 10 ).
	// The third looks like a vertical position (0 = top for the map warnings, 2 = bottom); the fourth is always 1.
	void PaintText( const char *pText, const Color &color, int nVertPos, int nHorzPos, int nMaxLines );
	void PaintClipText( CDmeClip *pClip, DmeTime_t movieTime );

	// Paints the black borders around the engine window
	void PaintEngineBorders( int x, int y, int w, int h );

	// Paints the engine window	itself
	void PaintEngineWindow( int x, int y, int w, int h );

	// Paints the engine window	itself
	void PaintCachedAVI( CDmeFilmClip *pClip, int x, int y, int w, int h );

	void PreviewChangedHelper( EPreviewChangeType eChangeType, char const *pchReason, bool bRebuildHiearchy, bool bSelectionChanged );

public:
	// SFM: IRenderListener overrides (vftable 0xaf4abc, this+0x24c)
	// DECOMP: soft
	virtual int			Slot0_0a2b20();
	virtual int			Slot1_317640();
	virtual CDmeCamera	*Slot2_3151c0();
	virtual void		Slot3_3136c0();
	virtual void		Slot4_316bf0();
	virtual void		Slot6_3136d0( int nFrame, int nFrameCount );
	virtual void		Slot7_313880( const VMatrix &mat );
	virtual VMatrix		&Slot8_313890();
	bool				Unk_315060( int nIndex );	// SFM: 0x315060 returns false for a bad index / no work camera
	bool				Unk_313710() const;
	// SFM: work camera parent seen through the viewport: NULL unless the +0x3e2 flag (work camera view) is set
	// (0x313490; CToolViewportBase::OnTick 0x309980 +0xa0)
	CDmeDag				*GetWorkCameraParent();
	void				Unk_313720( bool bState );
	// SFM: latches the real time (+0x3f0) and the camera focal distance (+0x3ec) once when b is set, flag +0x3e9 (0x313780)
	void				Unk_313780( bool b, CDmeCamera *pCamera );
	void				Unk_315310();
	// SFM: focal-distance drag while the +0x3e9 latch is set (0x3137e0; called from CameraHelper::Think 0x2f6780 +0x263)
	float				Unk_3137e0( int nDelta, CDmeCamera *pCamera );
	// SFM: 0x3140a0 (IRenderListener slot 1 0x317640 +0x9b): +0x3e1 set, not the work camera, not recording, and the
	// document idle (progressive refinement on, five document queries false)
	bool				Unk_3140a0();
	// SFM: 0x314e10: the move tool is active and its manipulator is dragging (C3DMoveTransformTool::Paint 0x2facd0)
	bool				Unk_314e10();
	bool				Unk_314360();	// SFM: 0x314360
	void				Unk_317db0();	// SFM: 0x317db0 saved-camera push
	// SFM: CMovieDoc::SetupInitialOrtho moved to the viewport (0x3145f0, called from SetOrthoCamera 0x3178f0 +0x4c)
	void				SetupInitialOrtho( CDmeCamera *pCamera );
	// SFM: CMovieDoc::SetAutoFocusDepth moved to the viewport (0x317100)
	void				SetAutoFocusDepth( float fX, float fY );
	// DECOMP: endsoft
	void				SetCurrentCamera( CDmeCamera *pCamera );	// SFM: 0x317780 (string names it)
	bool				GetCameraTransform( matrix3x4_t &matAbsTransform );	// SFM: 0x315bb0 (moved from CMovieDoc)
	// DECOMP: soft
	void				Unk_3153e0();
	// SFM: reset the transform pivot (0x315c50; CToolViewportBase::OnResetTransformPivot 0x3080d0 passes viewCenter != 0)
	void				Unk_315c50( bool bViewCenter );
	// SFM: work-camera toggle and light-as-camera setter moved here from CMovieDoc (CToolViewportBase::OnCommand
	// 0x3081f0 "ToggleWorkCamera": 0x317700( bool ), 0x317740( NULL ))
	void				Unk_317700( bool bActive );
	void				Unk_317740( CDmeLight *pLight );
	// DECOMP: endsoft
protected:

	// SFM: no field at +0x254: 0x250..0x255 are the six 1-byte panel-map / message / keybinding register members (ctor 0x3180b0)
	int							m_nSFMUnknown258;			// SFM: +0x258 = ifm tool call 0x2c97f0( &IRenderListener ) in ctor 0x3180b0
	vgui::HFont					m_ClipTextFont;				// SFM: +0x25c (ApplySchemeSettings 0x3131c0)
	int							m_nCachedAVITexture;		// SFM: +0x260
	int							m_nEngineOutputTexture;		// SFM: +0x264
	CMovieDoc					*m_pDoc;					// SFM: +0x268 (IsOrtho 0x313450)

	CUtlVector< CBase3DViewportTool * >	m_Tools;			// SFM: +0x26c

	C3DCameraTool				*m_pCameraTool;				// SFM: +0x280
	C3DMoveTransformTool		*m_pMoveTxFormTool;			// SFM: +0x284

	int							m_nActiveTool;				// SFM: +0x288

	CDmeTransformPath			m_PlotPoint;				// SFM: +0x28c
	// SFM: m_vWorldPivot is gone (UpdateControlPivot moved to CAnimationSetControl, 0x1e04e0) and the SFM
	// CDmeTransformPath is 0x140 bytes (ctor 0x305480 stores up to +0x13c; donor sizeof is 0x13c)
//	char						m_SFMPlotPointTail[ 4 ];	// SFM: now modelled by the lane dmetransformpath.h (0x140 bytes)

	// SFM: bitfield at +0x3cc. Getters: 0x3134e0 labels (bit 2), 0x313510 locators (bit 3), 0x313540 path
	// (bit 4), 0x313690 mouse waving (bit 5) -- AppendViewOptionsSubMenu 0x2fdcd0 / AppendTransformPathOptionsSubMenu
	// 0x2fd750. Hide-paths, key-times, bumpers, bookmarks, plot-point-relative and pulse left this bitfield
	// (key times / bumpers / bookmarks / relative / pulse are bits 0..4 of +0x294 = m_PlotPoint +8: getters
	// 0x313380, 0x313570, 0x3135a0, 0x313600, 0x313640; lane dmetransformpath.h).
	// SFM: selecting is bit 0: the only bit-0 setter 0x3131f0 is called once, from ToolThink 0x2fcf40 +0x239, with
	// (m_Mode == MODE_SELECTING); C3DMoveTransformTool no longer calls SetUpdatingCamera (no other bit setter).
	bool						m_bSelectingTransforms : 1;
	bool						m_bUpdatingCamera : 1;
	bool						m_bShowTransformLabels : 1;
	bool						m_bShowTransformLocators : 1;
	bool						m_bShowTransformPath : 1;
	bool						m_bMouseWaving : 1;
	bool						m_bRunningTimeSelection : 1;
	bool						m_bHidePathsWhenUpdatingCamera : 1;

	// SFM: m_transformPathDuration / m_flPathFramesPerSecond are gone (ctor 0x3180b0 stores nothing at +0x3d0)
	int							m_PreviewChangeType;		// SFM: +0x3d0
	DmeTime_t					m_CurrentPreviewTime;		// SFM: +0x3d4 (ctor: DMETIME_MINTIME)
	DmeTime_t					m_SelectedPlotPointTime;	// SFM: +0x3d8 (ctor: DMETIME_MINTIME)
	CDmeHandle< CDmeTransform >	m_hSelectedTransform;		// SFM: +0x3dc (UpdatePivotAndPlotPoint 0x316c10 +0x5f / +0xc0)
	bool						m_bSFMRenderPending;		// SFM: +0x3e0 (IRenderListener slot 3 0x3136c0 sets it)
	bool						m_bSFMUnknown3e1;			// SFM: +0x3e1 (slot 6 0x3136d0)
	bool						m_bSFMUnknown3e2;			// SFM: +0x3e2 (0x313710; slot 2 0x3151c0 picks the work camera)
	CDmeHandle< CDmeLight >		m_hLightUsedAsCamera;		// SFM: +0x3e4 (ctor 0x3180b0 +0x207; moved from CMovieDoc: GetCurrentCameraOrLight 0x3151f0 tests it first)
	bool						m_bSFMUnknown3e8;			// SFM: +0x3e8 (setter 0x313720)
	bool						m_bSFMUnknown3e9;			// SFM: +0x3e9 (0x313780)
	bool						m_bShowTransformManipulatorDepthPlane;	// SFM: +0x3ea (0x313750)
	// SFM: new fields (ctor 0x3180b0): two floats, a VMatrix (MatrixSetIdentity), a bool (= true),
	// a CUtlVector of 0x90-byte items preallocated to 10, an int (= -1); sizeof 0x450
	float						m_flSFMUnknown3ec;
	float						m_flSFMUnknown3f0;
	VMatrix						m_SFMMatrix3f4;
	bool						m_bSFMUnknown434;
	CUtlVector< SFMSavedCamera_t >	m_SavedCameras;		// SFM: +0x438, CUtlVector( 0, 10 ) of 0x90-byte items (ctor 0x3180b0 +0x24e)
	int							m_nSFMUnknown44c;
};

#endif // VIEWPORTAREA_H
