//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef BXCLIPPLAYER_H
#define BXCLIPPLAYER_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"


//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class CMovieDoc;

namespace vgui
{
	class ImagePanel;
	class Button;
	class RadioButton;
	class CheckButton;
	class ToggleButton;
	class IScheme;
}

class CSliderNoTicks;
class CDmeTransform;
class CAssetPickerFrame;


//-----------------------------------------------------------------------------
// Purpose: panel of vcr controls
//-----------------------------------------------------------------------------
// SFM: global int read by the ClipPlayer ctor (0x20a3d0 +0x2d9: mocap buttons are shown/enabled when nonzero).
// Name is a placeholder shared with other lanes' soft fact.
// DECOMP: soft
extern int g_nUnk_f31d28;
// DECOMP: endsoft

class ClipPlayer : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( ClipPlayer, vgui::EditablePanel );

public:
	// SFM: shipped vgui::EditablePanel overrides 4 Panel virtuals the SDK header lacks; stock ??_7ClipPlayer
	// (stored by 0x20a3d0) slots 23/117/142/210 -> 0x9b57b0/0x9b7070/0x9b6f70/0x9b94a0. Soft stand-ins.
	// DECOMP: soft
	virtual int SFM_Unknown_ClientSlot23();
	virtual void OnMouseWheeled( int delta );
	virtual void PostChildPaint();
	virtual void OnLayoutFileChanged( const char *filename );
	// DECOMP: endsoft

public:

	ClipPlayer(vgui::Panel *parent, const char *panelName );

	virtual void OnCommand( char const *cmd );

	MESSAGE_FUNC_PARAMS	( OnDocumentChanged,"DocumentChanged", data );
	// SFM: only "DocumentChanged" is still registered (ctor 0x20a3d0 calls a single InitVar, 0x20a330, and m_pDoc
	// sits at +0x248 right after the 0x244-byte EditablePanel); the other handlers are plain methods.
	void			OnRecordGame();
	void			OnCancelRecord();
	void			OnShowBspPicker();
	void			OnBspSelected( KeyValues *data );
	void			OnChooseMidiSource();
	void			OnCancelChooseMidiSource();

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme );

	virtual void	OnTick();

	void			PerformLayout();

private:
	void			CreateRecordDialog();

	CMovieDoc		*m_pDoc;

	vgui::Button	*m_pFirstFrame;
	vgui::Button	*m_pPrevFrame;

	vgui::Button	*m_pTogglePlayback; // play/pause button

	vgui::Button	*m_pNextFrame;

	vgui::Button	*m_pRecordGame;

	vgui::Button	*m_pPrevClipTop;
	vgui::Button	*m_pNextClipTop;

	vgui::Button	*m_pLastFrame;

	vgui::Button	*m_pTrackMidiTime;

	vgui::Button	*m_pRepeatType;

	// SFM: two new buttons, "PreviewMocap" (+0x274) and "RecordMocap" (+0x278) (ctor 0x20a3d0 +0x2b8 / +0x321)
	vgui::Button	*m_pPreviewMocap;
	vgui::Button	*m_pRecordMocap;

	// share the record dialog between various clip players
	static vgui::Frame			*s_pRecordGameDialog;
	static CAssetPickerFrame	*s_pBspPickerFrame;
	static vgui::Frame			*s_pMidiSourceDialog;

	float				m_flParentAlpha;
};

#endif // BXCLIPPLAYER_H
