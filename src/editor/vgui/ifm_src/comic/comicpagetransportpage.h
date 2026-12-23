//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICPAGETRANSPORTPAGE_H
#define COMICPAGETRANSPORTPAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"
#include "comicmodes.h"

class CComicBookController;
class CComicPageTransportView;
class CComicButtonLabel;
class CComicButtonTextEntry;
class CDmeComicPage;
class CCairoContext;
class CComicCustomPageDialog;

class CComicPageTransportPage : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CComicPageTransportPage, vgui::EditablePanel );

public:

	CComicPageTransportPage( vgui::Panel *pParent, const char *pPanelName );
	~CComicPageTransportPage();

	virtual void OnDocumentHasChanged();

	virtual void UpdatePageNumberTextEntry();
	virtual void UpdatePageTransportPageWithContext( CDmeComicPage *page, CCairoContext *sourceContext, float scaleFactor );
	virtual void UpdateContent( bool performRelayout );

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void OnSizeChanged( int nNewWidth, int nNewHeight );
	virtual bool HasContextMenu();
	virtual void EnsureSelectedPageIsVisible();

	MESSAGE_FUNC_PARAMS( OnScrollBarSliderMoved, "ScrollBarSliderMoved", params );

	MESSAGE_FUNC_PARAMS( OnTextNewLine, "TextNewLine", params );
	MESSAGE_FUNC_PARAMS( OnOpenContextMenu, "OpenContextMenu", params  );

	MESSAGE_FUNC( OnCreateNewComic, "CreateNewComic" );
	MESSAGE_FUNC( OnCreate15Pages, "Create15Pages" );
	MESSAGE_FUNC( OnCreateNewPage, "CreateNewPage" );
	MESSAGE_FUNC_INT_INT( OnAddPageWithDimension, "AddPageWithDimension", x, y);
	MESSAGE_FUNC( OnShowCustomPageDialog, "ShowCustomPageDialog" );
	MESSAGE_FUNC_INT( OnSetLayout, "SetLayout", direction);

	MESSAGE_FUNC( OnCut, "Cut" );
	MESSAGE_FUNC( OnCopy, "Copy" );
	MESSAGE_FUNC( OnPaste, "Paste" );
	MESSAGE_FUNC( OnDelete, "Delete" );
	MESSAGE_FUNC( OnSelectAll, "SelectAll" );

	MESSAGE_FUNC( OnGoFirstPage, "GoFirstPage" );
	MESSAGE_FUNC( OnGoLastPage, "GoLastPage" );
	MESSAGE_FUNC( OnGoPreviousPage, "GoPreviousPage" );
	MESSAGE_FUNC( OnGoNextPage, "GoNextPage" );
	MESSAGE_FUNC( OnGoSelectedPage, "GoSelectedPage" );
	MESSAGE_FUNC( OnGoVisiblePagesForward, "GoVisiblePagesForward" );
	MESSAGE_FUNC( OnGoVisiblePagesBackward, "GoVisiblePagesBackward" );

	MESSAGE_FUNC( OnShowComicSettingsInMovieMaker, "ShowComicSettingsInMovieMaker" );

	MESSAGE_FUNC_PARAMS( OnAddCustomPage, "AddCustomPage", params  );

	// SFM: four new handlers (ctor 0x42710 InitVars 0x424d0/0x42560/0x425f0/0x42680, vftable slots 286-289)
	MESSAGE_FUNC( OnCursorLeft, "CursorLeft" );
	MESSAGE_FUNC( OnCursorRight, "CursorRight" );
	MESSAGE_FUNC( OnCursorUp, "CursorUp" );
	MESSAGE_FUNC( OnCursorDown, "CursorDown" );

private:
	KEYBINDING_FUNC_NODECLARE( cc_space, KEY_SPACE, 0, OnGoNextPage, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_backspace, KEY_BACKSPACE, 0, OnGoPreviousPage, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_home, KEY_HOME, 0, OnGoFirstPage, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_end, KEY_END, 0, OnGoLastPage, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_pageup, KEY_PAGEUP, 0, OnGoVisiblePagesBackward, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_pagedown, KEY_PAGEDOWN, 0, OnGoVisiblePagesForward, "", 0 );

	KEYBINDING_FUNC_NODECLARE( cc_cut, KEY_X, vgui::MODIFIER_CONTROL, OnCut, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_copy,	KEY_C, vgui::MODIFIER_CONTROL, OnCopy, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_paste,	KEY_V, vgui::MODIFIER_CONTROL, OnPaste,	"", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_delete, KEY_DELETE, 0, OnDelete, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_selectall, KEY_A, vgui::MODIFIER_CONTROL, OnSelectAll, "", 0 );

	// SFM: arrow-key bindings (ctor 0x42710 +0x43f..+0x517)
	KEYBINDING_FUNC_NODECLARE( cc_cursorleft, KEY_LEFT, 0, OnCursorLeft, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_cursorright, KEY_RIGHT, 0, OnCursorRight, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_cursorup, KEY_UP, 0, OnCursorUp, "", 0 );
	KEYBINDING_FUNC_NODECLARE( cc_cursordown, KEY_DOWN, 0, OnCursorDown, "", 0 );

	void UpdateScrollerRange();
	void CreateUI();
	vgui::Menu *CreateLayoutMenu( vgui::Menu *parentMenu );

	// SFM: the 8 extra bytes before m_hContextMenu (stock +0x274) are the 1-byte register members of the 4 new
	// message handlers and 4 new key bindings declared above (they replace the former m_SFMUnknown[ 8 ] pad)
	vgui::DHANDLE< vgui::Menu >	m_hContextMenu;
	vgui::DHANDLE< CComicCustomPageDialog > m_hCustomPageDialog;

	CComicPageTransportView *m_pPageTransportView;

	CComicButtonLabel *m_pTotalPagesLabel;
	CComicButtonTextEntry *m_pCurrentPageNumberTextEntry;

	vgui::ScrollBar *GetActiveScrollBar();
	vgui::ScrollBar *m_pVerticalScrollBar;
	vgui::ScrollBar *m_pHorizontalScrollBar;
};

#endif // COMICPAGETRANSPORTPAGE_H
