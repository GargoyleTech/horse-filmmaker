//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICBUTTONLABEL_H
#define COMICBUTTONLABEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/label.h"
#include "vgui/IScheme.h"

using namespace vgui;

class CComicButtonLabel : public Label
{
	DECLARE_CLASS_SIMPLE( CComicButtonLabel, Label );
	// SFM: base-class overrides present in stock vftable but missing from SDK headers, e.g. vftable +0x180 -> 0x9c9f80 (Label override missing from SDK header); soft stand-in so the slot binds
	// DECOMP: soft
public:
	virtual bool SFM_Unknown_ApplySettingsSubKey( KeyValues *pSubKey );
	virtual void SFM_Unknown_PanelSlot211( int a1 );
	// DECOMP: endsoft

public:

	CComicButtonLabel( Panel *parent, const char *panelName, const char *text );
	~CComicButtonLabel();

	virtual void ApplySchemeSettings( IScheme *pScheme );

	virtual void Paint();

protected:

private:

	Color m_BrightColor;
};

#endif // COMICBUTTONLABEL_H
