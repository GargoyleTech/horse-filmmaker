//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef STATUSBAR_H
#define STATUSBAR_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"
#include "datamodel/dmehandle.h"

class CDmeClip;
class CMovieDoc;
class CConsolePage;
class CStatusBarColorPicker;
class CFPSMenu;
namespace vgui
{
	class Label;
}

enum TransientHintPriority_t;
// SFM: CStatusBar gained a second base with one virtual: stock RTTI .?AVISnappingHasChangedListener@@,
// vftable 0xac7bd8 (1 pure slot), placed at CStatusBar+0x244 (ctor 0x2e5f90 +0x36), CStatusBar override 0x2e52f0 (ret 8).
// Its real method name/signature is unknown.
// DECOMP: soft
class ISnappingHasChangedListener
{
public:
	virtual void OnSnappingHasChanged_Soft( bool bSnapping, bool bFrameSnapping ) = 0;	// SFM: byte args (0x2e52f0 +0x3/+0x24)
};
// DECOMP: endsoft

class CStatusBar : public vgui::EditablePanel, public ISnappingHasChangedListener // SFM: second base (see above)
{
	DECLARE_CLASS_SIMPLE( CStatusBar, vgui::EditablePanel )
public:
	CStatusBar( vgui::Panel *parent, char const *panelName );
	// SFM: explicit dtor removes the +0x244 listener from the tool (??_G 0x2e53b0)
	virtual ~CStatusBar();

	void			UpdateMemoryUsage( float mbUsed );
	void			ShowHint( char const *txt ); // Set to NULL to clear it
	void			ShowTransientHint( TransientHintPriority_t priority, char const *pText ); // Gets cleared after one frame, the ShowHint text, though, overrides this

private:
	virtual void	PerformLayout();
	virtual void	ApplySchemeSettings(vgui::IScheme *pScheme);

	virtual void	OnThink();

	void ClearTransientHint();

	// SFM: ISnappingHasChangedListener override (0x2e52f0, slot 0 of the +0x244 vftable)
// DECOMP: soft
	virtual void OnSnappingHasChanged_Soft( bool bSnapping, bool bFrameSnapping );
// DECOMP: endsoft

	MESSAGE_FUNC_PARAMS( OnDocumentChanged, "DocumentChanged", data );
	MESSAGE_FUNC( OnDataChanged, "DataChanged" );
	MESSAGE_FUNC( OnToggleSnapping, "ToggleSnapping" );
	MESSAGE_FUNC( OnToggleFrameSnapping, "ToggleFrameSnapping" );

	CConsolePage		*m_pConsole;
	vgui::Label			*m_pLabel;
	vgui::Label			*m_pInfo;
	vgui::Label			*m_pTransientHint;
	vgui::Label			*m_pMemory;
	CFPSMenu			*m_pFPS;
	vgui::Label			*m_pProgressiveRefinement;
	vgui::Label			*m_pGameTime;
	vgui::Button		*m_pFrameSnapping;
	vgui::Button		*m_pSnapping;
	vgui::Label			*m_pLastSnapReason;
	CMovieDoc			*m_pDoc;
	CStatusBarColorPicker	*m_pColorBar;
	float				m_flLastFPSSnapShot;
	// SFM: m_bFrameSnapping / m_bSnapping removed (stock m_szLastSnapReason at +0x288 right after m_flLastFPSSnapShot +0x284; ctor 0x2e5f90 +0x450)
	char				m_szLastSnapReason[ 128 ];
	float				m_flLastSnapReasonChangeTime;
	int					m_nTransientHintFrame;
	TransientHintPriority_t m_eTransientHintPriority;
};

#endif // STATUSBAR_H
