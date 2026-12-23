//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef TRACKGROUPVISIBILITYPANEL_H
#define TRACKGROUPVISIBILITYPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"


//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class CDmeClip;

namespace vgui
{
	class Button;
	class CheckButtonList;
}


//-----------------------------------------------------------------------------
// Purpose: Main app window
//-----------------------------------------------------------------------------
class CTrackGroupVisibilityPanel : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CTrackGroupVisibilityPanel, vgui::Frame );
	// SFM: shipped vgui::EditablePanel overrides 4 Panel virtuals the SDK header lacks; stock CTrackGroupVisibilityPanel vftable
	// slots 23/117/142/210 -> 0x9b57b0/0x9b7070/0x9b6f70/0x9b94a0 (EditablePanel code). Soft stand-ins.
	// DECOMP: soft
	virtual int SFM_Unknown_ClientSlot23();
	virtual void OnMouseWheeled( int delta );
	virtual void PostChildPaint();
	virtual void OnLayoutFileChanged( const char *filename );
	// SFM: shipped vgui::Frame also overrides slots 96 (+0x180 -> 0x9bb780) and 201 (+0x324 -> 0x3ca10).
	virtual bool SFM_Unknown_ApplySettingsSubKey( KeyValues *pKV );
	virtual const char *SFM_Unknown_PanelSlot201();
	// DECOMP: endsoft

public:
	CTrackGroupVisibilityPanel( vgui::Panel *pParent );

	// Inherited from Frame
	virtual void OnCommand( const char *pCommand );

	// Purpose: Activate the dialog
	void DoModal( CDmeClip *pClip );

private:
	// Revert changes
	void RevertChanges( );

	MESSAGE_FUNC_INT( OnCheckButtonChecked, "CheckButtonChecked", itemid );

	vgui::CheckButtonList *m_pCheckButtonList;
	vgui::Button *m_pOkButton;
	vgui::Button *m_pCancelButton;
};


#endif // TRACKGROUPVISIBILITYPANEL_H
