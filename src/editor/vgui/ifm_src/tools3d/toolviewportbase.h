//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef TOOLVIEWPORT_H
#define TOOLVIEWPORT_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"
#include "vgui/KeyCode.h"
#include "moviemaker.h"

//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class ClipPlayer;
class CMovieDoc;
class CTimeCode;
class CViewPortArea;
class CClipScrubber;
class CDmeTransform;
class CDmeCamera;
class CPresetSlider;

namespace vgui
{
	class Menu;
	class Label;
}

//-----------------------------------------------------------------------------
// Purpose: This is a "frame" which is used to position the engine
//-----------------------------------------------------------------------------
class CToolViewportBase : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CToolViewportBase, vgui::EditablePanel );

public:
	CToolViewportBase( Panel *parent, const char *panelName, bool bFullScreen );
	~CToolViewportBase();

	// SFM: the stock message map (ctor 0x30a990 calls 22 InitVars 0x309cb0..0x30a8f0; vftable 0xaf3...: slots
	// 258..279) has no LoadMap / UnloadMap / EngineCameraEffects / AssetSelected / ShowPresetSlider / SliderDragEnd
	// and three new messages: ToggleShotIDOverlay (after ToggleStereoFlip), ResetTransformPivot and
	// DeleteObjectsOutsideCurrentCameraFrustum (last). The new handler names are invented from the message strings.
	// DECOMP: soft=CToolViewportBase::OnToggleShotIDOverlay,CToolViewportBase::OnResetTransformPivot,CToolViewportBase::OnDeleteObjectsOutsideCurrentCameraFrustum
	// DECOMP: soft=?InitVar@PanelMessageFunc_OnToggleShotIDOverlay@CToolViewportBase@@SAXXZ,?InitVar@PanelMessageFunc_OnResetTransformPivot@CToolViewportBase@@SAXXZ,?InitVar@PanelMessageFunc_OnDeleteObjectsOutsideCurrentCameraFrustum@CToolViewportBase@@SAXXZ
	MESSAGE_FUNC_PARAMS( OnOpenContextMenu, "OpenContextMenu", params );
	void OnLoadMap();
	void OnUnloadMap();
	MESSAGE_FUNC_INT( OnToggleStereoFlip, "ToggleStereoFlip", mask );
	MESSAGE_FUNC_INT( OnToggleShotIDOverlay, "ToggleShotIDOverlay", mask );
	MESSAGE_FUNC_INT( OnDrawGameRenderableInTool, "DrawGameRenderableInTool", mask );
	MESSAGE_FUNC_INT( OnDrawRecordedRenderableInTool, "DrawRecordedRenderableInTool", mask );
	MESSAGE_FUNC( OnDrawPuppetsInGame, "DrawPuppetsInGame" );
	MESSAGE_FUNC( OnRaycastingParticles, "RaycastingParticles" );
	MESSAGE_FUNC( OnEnableLighting, "EnableLighting" );
	MESSAGE_FUNC( OnDrawHUD, "DrawHUD" );
	MESSAGE_FUNC( OnShowFocalPlane, "ShowFocalPlane" );
	MESSAGE_FUNC( OnShowCameraFrustum, "ShowCameraFrustum" );
	MESSAGE_FUNC( OnShowViewTargets, "ShowViewTargets" );
	void OnEngineCameraEffects();
	MESSAGE_FUNC( OnFullscreenControls, "FullscreenControls" );
	MESSAGE_FUNC( OnTeleportSetsFOV, "TeleportSetsFOV" );
	MESSAGE_FUNC( OnTeleportPlayerToCamera, "TeleportPlayerToCamera" );
	MESSAGE_FUNC( OnResetPlayerRollAndFOV, "ResetPlayerRollAndFOV" );
	MESSAGE_FUNC( OnTriggerTempEntsOnDeactivate, "TriggerTempEntsOnDeactivate" );
	MESSAGE_FUNC_INT( OnSetTimeDisplayMode, "SetTimeDisplayMode", mask );
	MESSAGE_FUNC( OnSnapTo720p, "SnapTo720p" );
	MESSAGE_FUNC( OnProgressiveRefinementSettings, "ProgressiveRefinementSettings" );
	MESSAGE_FUNC_INT( OnResetTransformPivot, "ResetTransformPivot", viewCenter );
	MESSAGE_FUNC_INT( OnDeleteObjectsOutsideCurrentCameraFrustum, "DeleteObjectsOutsideCurrentCameraFrustum", toolObjectMask );
	void OnAssetSelected( KeyValues *params );
	void OnShowPresetSlider( const char *pPresetName );

	void OnSliderDragEnd( int position );

	virtual Color GetBgColor();

	virtual void ActivateBuildMode();

	void	GetEngineBounds( int& x, int& y, int& w, int& h );
	void	GetEngineBoundsLocal( int& x, int& y, int& w, int& h );

	static bool	AreFullScreenControlsVisible();

	CViewPortArea *GetViewportArea();

	virtual void OnKeyCodePressed ( vgui::KeyCode code );
	virtual void OnKeyCodeReleased( vgui::KeyCode code );
	virtual void OnTick();
	virtual void OnCommand( const char *pCommand );
	CMovieDoc	*GetDocument();

	bool ShouldRebuildThumbnails();
	void SetShouldRebuildThumbnails( bool state );

	// SFM: new virtual at vftable slot 280 (stock 0x309650, ret 0x14): the donor free MovieMaker_GetViewport
	// (toolviewportpage.cpp) became a member working on 'this' instead of g_pViewport. Name invented.
	virtual void Slot280_309650( int &x, int &y, int &w, int &h, bool &enabled );

	// shot navigation
	KEYBINDING_FUNC( cliptop,     KEY_UP,   0, OnKBClipTop,     "#cliptop_help", 0 );
//	KEYBINDING_FUNC( clipbottom,  KEY_DOWN, 0, OnKBClipBottom,  "#clipbottom_help", 0 );
	KEYBINDING_FUNC( nextcliptop, KEY_DOWN, 0, OnKBNextClipTop, "#nextcliptop_help", 0 );

	// frame navigation
	KEYBINDING_FUNC( prevframe, KEY_LEFT,  0, OnKBPrevFrame, "#prevframe_help", 0 );
	KEYBINDING_FUNC( nextframe, KEY_RIGHT, 0, OnKBNextFrame, "#nextframe_help", 0 );
	KEYBINDING_FUNC( prevhalfsecond, KEY_LEFT,  vgui::MODIFIER_CONTROL, OnKBPrevHalfSecond, "#prevhalfsecond_help", 0 );
	KEYBINDING_FUNC( nexthalfsecond, KEY_RIGHT, vgui::MODIFIER_CONTROL, OnKBNextHalfSecond, "#nexthalfsecond_help", 0 );

	// sequence navigation
	KEYBINDING_FUNC( sequencetop,    KEY_HOME, 0, OnKBSequenceTop,    "#sequencetop_help", 0 );
	KEYBINDING_FUNC( sequencebottom, KEY_END,  0, OnKBSequenceBottom, "#sequencebottom_help", 0 );
	KEYBINDING_ADDBINDING( sequencetop,    KEY_UP,   vgui::MODIFIER_SHIFT );
	KEYBINDING_ADDBINDING( sequencebottom, KEY_DOWN, vgui::MODIFIER_SHIFT );

	// edit navigation
	KEYBINDING_FUNC( prevedit, KEY_UP,   vgui::MODIFIER_CONTROL, OnKBPrevEdit, "#prevedit_help", 0 );
	KEYBINDING_FUNC( nextedit, KEY_DOWN, vgui::MODIFIER_CONTROL, OnKBNextEdit, "#nextedit_help", 0 );

	KEYBINDING_FUNC( stick_in, KEY_I, 0, OnStickInPosition, "#stick_in_help", 0 );
	KEYBINDING_FUNC( roll_in, KEY_I, vgui::MODIFIER_SHIFT, OnRollInPosition, "#roll_in_help", 0 );
	KEYBINDING_FUNC( stick_out, KEY_O, 0, OnStickOutPosition, "#stick_out_help", 0 );
	KEYBINDING_FUNC( roll_out, KEY_O, vgui::MODIFIER_SHIFT, OnRollOutPosition, "#roll_out_help", 0 );

	KEYBINDING_FUNC( splitclip, KEY_K, 0, OnKBSplitClip, "#splitclip_help", 0 );
	KEYBINDING_FUNC( bladetool, KEY_B, 0, OnKBBladeTool, "#bladetool_help", 0 );
	KEYBINDING_FUNC( createcamera, KEY_C, 0, OnKBCreateCamera, "#createcamera_help", 0 );

	// information display
	//KEYBINDING_FUNC( timedisplay, KEY_T, vgui::MODIFIER_CONTROL, OnKBTimeDisplayMode, "#timedisplay_help", 0 );

	// modification layer operations
	KEYBINDING_FUNC( cancelModification, KEY_ESCAPE, 0, OnKBCancelModificationLayer, "#cancelModification_help", 0 );
	KEYBINDING_FUNC( finishModification, KEY_ENTER, 0, OnKBFinishModificationLayer, "#finishModification_help", 0 );
	KEYBINDING_ADDBINDING( finishModification, KEY_D, vgui::MODIFIER_CONTROL );

	KEYBINDING_FUNC( ts_selectall,		KEY_A, vgui::MODIFIER_CONTROL,			OnSelectAll,		"#ts_selectall_help", 0 );
	KEYBINDING_FUNC( ts_invert,			KEY_I, vgui::MODIFIER_CONTROL, OnTimeSelectionInvert, "#ts_invert_help", 0 );

	KEYBINDING_FUNC( presetQuickMenu,	KEY_W, 0,					OnActivatePresetQuickMenu,	"#presetQuickMenu_help", 0 );
	KEYBINDING_FUNC( repeatQuickPreset,	KEY_W, vgui::MODIFIER_ALT,	OnRepeatQuickPreset,		"#repeatQuickPreset_help", 0 );

protected:

	void StartDraggingPresetSlider( float flAmount );
	// SFM: snap helper on the viewport (0x307bd0: resizes the owning ToolWindow via PropertySheet), called by
	// OnSnapTo720p 0x307f60 with ( 720, 1280 )
	// DECOMP: soft
	void Unk_307bd0( int nHeight, int nWidth );
	// DECOMP: endsoft

	// NOTE: These are all static because we have a fullscreen + non-fullscreen version
	static Color m_bgColor;

	static bool	m_bFullscreenControlsVisible;
	static bool	m_bRebuildThumbnails;
	static bool	m_bDrawHUD;
	static bool m_bTeleportSetsFOV;
	static bool m_bTriggerTempEntsOnDeactivate;

	ClipPlayer					*m_pPlayer;
	CTimeCode					*m_pTimeCode;
	CViewPortArea				*m_pViewportArea;
	CClipScrubber				*m_pScrubber;

	vgui::Label					*m_pActiveClipTextLabel;
	vgui::Button				*m_pActiveCameraTextButton;

	vgui::Label					*m_pActiveClipText;
	vgui::Label					*m_pActiveCameraText;
	vgui::Label					*m_pActiveShotText;

	vgui::DHANDLE< vgui::Menu >	m_hContextMenu;
	// SFM: the preset quick-menu / preset slider members are gone: m_hContextMenu at +0x29c is the last field
	// (ctor 0x30a990; ??_8CToolViewportPage vbase offset 0x2a0 from the vbptr at +4, alloc 0x2a4). Made static so
	// the donor preset bodies still compile.
	enum { NUM_PRESET_MENUS = 4 };
	static vgui::DHANDLE< vgui::Menu >	m_PresetMenus[ NUM_PRESET_MENUS ];
	static bool						m_bQuickPresetMenuActive;

	static int							m_nMouseResetPosX;
	static int							m_nMouseResetPosY;
	static float						m_PreviousSliderValue;
	static vgui::DHANDLE< CPresetSlider > m_hPresetSlider;
};


//-----------------------------------------------------------------------------
// Inline methods
//-----------------------------------------------------------------------------
inline CMovieDoc *CToolViewportBase::GetDocument()
{
	return g_pMovieMaker->GetDocument();
}

#endif // TOOLVIEWPORT_H
