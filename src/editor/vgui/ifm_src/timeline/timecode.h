//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef BXTIMECODE_H
#define BXTIMECODE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"

namespace vgui
{
	class Label;
}

class CMovieDoc;

class CTimeCode : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CTimeCode, vgui::EditablePanel );

public:

	CTimeCode( vgui::Panel *parent, char const *panelName );
	~CTimeCode();

	virtual void OnTick();

	MESSAGE_FUNC_PARAMS( OnDocumentChanged, "DocumentChanged", data );

	virtual void ApplySchemeSettings(vgui::IScheme *pScheme);

	virtual void SetCurrentTimeVisible( bool isVisible );
	virtual void SetShotTimeVisible( bool isVisible );
	virtual void SetShotNameVisible( bool isVisible );

	// SFM: shipped vgui::EditablePanel overrides 4 Panel virtuals the SDK header lacks; stock ??_7CTimeCode
	// (0xaee944) slots 23/117/142/210 -> 0x9b57b0/0x9b7070/0x9b6f70/0x9b94a0 (EditablePanel code). Soft stand-ins.
	// DECOMP: soft
	virtual int SFM_Unknown_ClientSlot23();
	virtual void OnMouseWheeled( int delta );
	virtual void PostChildPaint();
	virtual void OnLayoutFileChanged( const char *filename );
	// DECOMP: endsoft

private:

	void UpdateTimeDisplay();

	CMovieDoc		*m_pDoc;

	vgui::Label		*m_pCurTimeLabel;
	vgui::Label		*m_pCurTime;
	vgui::Label		*m_pShotTimeLabel;
	vgui::Label		*m_pShotTime;
	vgui::Label		*m_pShotName;
};

#endif // BXTIMECODE_H