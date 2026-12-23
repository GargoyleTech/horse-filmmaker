//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: Dialog to set the sound name
//
//=============================================================================

#ifndef SETSOUNDNAMEDIALOG_H
#define SETSOUNDNAMEDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "tier1/utlstring.h"

//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
namespace vgui
{
	class Button;
}



//-----------------------------------------------------------------------------
// Purpose: Modal dialog for picker
//-----------------------------------------------------------------------------
class CSetSoundNameDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CSetSoundNameDialog, vgui::Frame );

public:
	CSetSoundNameDialog( vgui::Panel *pParent, const char *pTitle );
	~CSetSoundNameDialog();

	// Inherited from Frame
	virtual void OnCommand( const char *pCommand );

	// SFM: shipped vgui::Frame/EditablePanel override Panel virtuals the SDK header lacks; the stock vftable
	// (stored by the dtor 0x2dce90) has slots 23/96/117/142/201/210 -> 0x9b57b0/0x9bb780/0x9b7070/0x9b6f70/
	// 0x3ca10/0x9b94a0 (vgui code, not the Panel port addresses). Soft stand-ins.
	// DECOMP: soft
	virtual int SFM_Unknown_ClientSlot23();
	virtual bool SFM_Unknown_ApplySettingsSubKey( KeyValues *pKV );
	virtual void OnMouseWheeled( int delta );
	virtual void PostChildPaint();
	virtual const char *SFM_Unknown_PanelSlot201();
	virtual void OnLayoutFileChanged( const char *filename );
	// DECOMP: endsoft

	// Purpose: Activate the dialog
	// The message "SetSoundName" will be sent if something is picked.
	// You can pass in keyvalues to get added to the message also.
	void DoModal( const char *pName, int nFirstNumber, int nClipCount, KeyValues *pContextKeyValues = NULL );

private:
	// SFM: no "FileSelected" message map entry: the stock ctor 0x2dcb30 has no PanelMessageFunc InitVar call and
	// the stock vftable (dtor 0x2dce90) ends before the donor's OnFileSelected slot.
	void OnFileSelected( KeyValues *params );
	void OnPickSoundDirectory();

	// Deletes the message
	void CleanUpMessage();

	// Computes the full path of the new sound
	void GetNewSoundFullPath( char *pBuf, int nBufSize );

	vgui::Button *m_pOkButton;
	vgui::Button *m_pCancelButton;
	vgui::CheckButton *m_pRenameClips;
	vgui::TextEntry *m_pNewSoundDirectory;
	vgui::Button *m_pSoundDirectoryPicker;
	vgui::TextEntry *m_pNewSoundName;
	vgui::TextEntry *m_pFirstNumber;
	vgui::TextEntry *m_pIncrement;
	vgui::TextEntry *m_pNumDigits;
	KeyValues *m_pContextKeyValues;
	CUtlString m_Title;

	static CUtlString s_LastDirectory;
};


#endif // SETSOUNDNAMEDIALOG_H
