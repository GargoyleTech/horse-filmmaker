//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICTEMPLATESPAGE_H
#define COMICTEMPLATESPAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"

class CComicBookController;
class CComicTemplatesContentView;

class CComicTemplatesPage : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CComicTemplatesPage, vgui::EditablePanel );
	// SFM: base-class overrides present in stock vftable but missing from SDK headers, e.g. slot 23 -> 0x9b57b0 (EditablePanel override missing from SDK header); soft stand-in so the slot binds
	// DECOMP: soft
public:
	virtual int SFM_Unknown_ClientSlot23();
	virtual void OnMouseWheeled( int delta );
	virtual void PostChildPaint();
	virtual void OnLayoutFileChanged( const char *file );
	// DECOMP: endsoft

public:

	CComicTemplatesPage( vgui::Panel *parent, const char *panelName );
	~CComicTemplatesPage();

	virtual void OnDocumentHasChanged();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual bool HasContextMenu();
	void OnCommand( const char *command );

private:
	void CreateUI();

	vgui::DHANDLE< vgui::Menu >	m_hContextMenu;

	CComicTemplatesContentView *m_ContentView;	
};

#endif // COMICTEMPLATESPAGE_H
