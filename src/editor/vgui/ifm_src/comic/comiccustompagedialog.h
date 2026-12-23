//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICCUSTOMPAGEDIALOG_H
#define COMICCUSTOMPAGEDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"

class CComicCustomPageDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CComicCustomPageDialog, vgui::Frame );
	// SFM: base-class overrides present in stock vftable but missing from SDK headers, e.g. slot 23 -> 0x9b57b0 (base override missing from SDK header); soft stand-in so the slot binds
	// DECOMP: soft
public:
	virtual int SFM_Unknown_ClientSlot23();
	virtual bool SFM_Unknown_ApplySettingsSubKey( KeyValues *pSubKey );
	virtual void OnMouseWheeled( int delta );
	virtual void PostChildPaint();
	virtual const char *SFM_Unknown_PanelSlot201();
	virtual void OnLayoutFileChanged( const char *file );
	// DECOMP: endsoft

public:
	CComicCustomPageDialog( vgui::Panel *pParent, const char *pTitle );
	~CComicCustomPageDialog();

	virtual void OnCommand( const char *pCommand );
	void DoModal( int defaultPageWidth, int defaultPageHeight );

private:
	vgui::Button *m_pOkButton;
	vgui::Button *m_pCancelButton;
	vgui::TextEntry *m_pPageWidthTextEntry;
	vgui::TextEntry *m_pPageHeightTextEntry;

};

#endif // COMICCUSTOMPAGEDIALOG_H