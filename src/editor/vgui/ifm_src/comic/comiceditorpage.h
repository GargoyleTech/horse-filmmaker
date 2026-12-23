//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICEDITORPAGE_H
#define COMICEDITORPAGE_H

#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"

#include "comicbookcontroller.h" // for modes
#include "movieobjects/idmeusersettingschangedlistener.h"

class CComicBookController;
class CComicEditorContentView;
class CComicPageView;
class CDmeComicPage;
class CDmeComicMetaObject;
class CComicViewPortArea;
class CComicToggleButton;
class CComicEditorOverlayView;

class CComicEditorPage : public vgui::EditablePanel, public IDmeUserSettingsChangedListener 
{
	DECLARE_CLASS_SIMPLE( CComicEditorPage, vgui::EditablePanel );
	// SFM: EditablePanel overrides in stock vftable missing from SDK headers (slot 23 -> 0x9b57b0, ctor 0x26790); soft stand-ins so the vftable slots bind
	// DECOMP: soft
public:
	virtual int SFM_Unknown_ClientSlot23();
	virtual void OnMouseWheeled( int delta );
	virtual void PostChildPaint();
	virtual void OnLayoutFileChanged( const char *file );
	// DECOMP: endsoft

public:

	CComicEditorPage( vgui::Panel *pParent, const char *pPanelName );
	~CComicEditorPage();

	virtual void OnDocumentHasChanged();
	virtual void OnUserSettingsChanged( KeyValues *data );

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	virtual bool HasContextMenu();

	virtual void SelectedPageWillChange( CDmeComicPage *pPage );
	virtual void SelectedPageHasChanged( CDmeComicPage *pPage );
	virtual void SelectObject( CDmeComicMetaObject *objectToSelect );

	virtual void OnSizeChanged( int nNewWidth, int nNewHeight );
	virtual void PerformLayout();

	virtual CComicPageView *GetPageView();
	// SFM: stock slot 264 (0x9fa9f0, returns a member) is new; OnModeHasChanged is slot 265 (EnterMode 0x10b0 calls +0x424)
	virtual int Slot264_9fa9f0();

	virtual void OnModeHasChanged( );
	virtual void OnSetFocus();

private:
	MESSAGE_FUNC_PARAMS( OnButtonToggled, "ButtonToggled", params );
	MESSAGE_FUNC( OnOpenContextMenu, "OpenContextMenu" );
	// SFM: stock slot 268 (0x256b0) is a new message handler (ctor 0x26790 calls its InitVar), CreateUI is slot 269
	MESSAGE_FUNC( Slot268_256b0, "Slot268_256b0" );

	virtual void CreateUI();
	
	CComicBookController *m_pComicBookController;
	vgui::DHANDLE< vgui::Menu >	m_hContextMenu;

	CComicEditorContentView *m_pContentView;
	CComicEditorOverlayView *m_pOverlayView;
	CComicPageView *m_pPageView;
	
	CComicToggleButton *m_pModeButton[ COMIC_MODES_COUNT ];
	CComicToggleButton *m_pTypeButton[ COMIC_LAYOUTTYPES_COUNT ];

	CComicViewPortArea *m_ViewPortArea;

	bool m_bCanSelectPanelsInLayoutModeStorage;
	bool m_bCanSelectBalloonsInLayoutModeStorage;


};

#endif // COMICEDITORPAGE_H
