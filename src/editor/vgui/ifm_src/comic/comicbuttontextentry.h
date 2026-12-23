//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICBUTTONTEXTENTRY_H
#define COMICBUTTONTEXTENTRY_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/textentry.h"
#include "vgui/IScheme.h"

using namespace vgui;

class CComicButtonTextEntry : public TextEntry
{
	DECLARE_CLASS_SIMPLE( CComicButtonTextEntry, TextEntry );
	// SFM: vftable +0x324 -> 0x47240 (TextEntry override missing from SDK header); soft stand-in so the slot binds
	// DECOMP: soft
public:
	virtual const char *SFM_Unknown_PanelSlot201();
	// DECOMP: endsoft

public:

	CComicButtonTextEntry( vgui::Panel *parent, const char *panelName );
	~CComicButtonTextEntry();

	virtual void ApplySchemeSettings( IScheme *pScheme );

	virtual void PaintBorder();
	virtual void PaintBackground();
	virtual void Paint();

protected:
	
private:

	Color m_BrightColor;
};

#endif // COMICBUTTONTEXTENTRY_H
