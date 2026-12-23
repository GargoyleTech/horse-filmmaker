//====== Copyright © 1996-2009, Valve Corporation, All rights reserved. =======
//
// Declaration of CGraphEditorPanel, a vgui panel which provides an interface
// to the graph editor.
//
//=============================================================================

#ifndef GRAPHEDITORTOOLBAR_H
#define GRAPHEDITORTOOLBAR_H
#ifdef _WIN32
#pragma once
#endif

#include "sfmobjects/grapheditor.h"
#include "sfmobjects/grapheditorview.h"
#include "vgui_controls/editablepanel.h"



typedef void (*FnGraphToolbarButtonPress )( int nButtonId, bool bDown, void *pData );

//-----------------------------------------------------------------------------
// The CGraphEditorToolbar class is an vgui panel which is displayed with the 
// graph editor panel and provides an interface for selecting graph editor 
// modes and providing an interface to graph editor operations.
//
//-----------------------------------------------------------------------------
class CGraphEditorPanel;
namespace vgui { class TextEntry; }

// SFM: the shipped toolbar is a horizontal bar (vftable 0xade45c, alloc 0x27c, ctor 0x2507e0): it also listens to
// the graph editor (IGraphEditorEventListener at +0x244, registered with CGraphEditor::AddEventListener 0x71c8d0)
// and owns two text entries for the key under the crosshair. Buttons have modes (image + tool tip per mode).
class CGraphEditorToolbar : public vgui::EditablePanel, public IGraphEditorEventListener
{
	DECLARE_CLASS_SIMPLE( CGraphEditorToolbar, vgui::EditablePanel );

public:

	// Constructor (SFM: the parent is the graph editor panel, kept at +0x250)
	CGraphEditorToolbar( CGraphEditorPanel *pParent, const char *pPanelName );

	// Apply the settings from the provided scheme file
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	// Update the layout of the tool bar, re-positioning the buttons based on the dimensions of the tool bar
	virtual void PerformLayout();

	// SFM: no Paint override (vftable 0xade45c).

	// Get the desired width of the toolbar for the specified height (SFM: declared only; not in stock)
	int GetDesiredWidth( int height );

	// Add a button to the toolbar (SFM: declared only; stock 0x2506e0 = AddButtonGroup + AddButtonMode + SetButtonMode)
	void AddButton( const char *name, const char *image, int nButtonId, int nGroup, int nColumn, bool toggle, FnGraphToolbarButtonPress pfnCallback, void *pData, const char *pToolTipText );

// DECOMP: soft
	// SFM: 0x2505a0 (name, id, group, toggle, callback, data)
	void AddButtonGroup( const char *name, int nButtonId, int nGroup, bool bToggle, FnGraphToolbarButtonPress pfnCallback, void *pData );
	// SFM: 0x2503d0
	void AddButtonMode( int nButtonId, int nMode, const char *pImage, const char *pToolTipText );
	// SFM: 0x24fcc0
	void SetButtonMode( int nButtonId, int nMode );
	// SFM: 0x250730 (called twice by the CGraphEditorPanel ctor 0x24da70): append a "Seperator" entry
	void AddSeparator_250730();
// DECOMP: endsoft

	// Set the pressed state of the specified button on the toolbar
	void SetButtonPressed( int nButtonId, bool bPressed ) const;

private:

	void ToggleButtonInGroup( vgui::Panel *pButton, int nGroup ) const;

// DECOMP: soft
	// SFM: 0x24fe00, shows the time / value of the key under the crosshair
	void UpdateKeyEntries();
	// SFM: 0x24f870, applies an edited entry (tail-called by OnTextKillFocus 0x24f970)
	void ApplyKeyEntry( KeyValues *params );
// DECOMP: endsoft

	MESSAGE_FUNC_PARAMS( OnButtonToggled, "ButtonToggled", params );
	MESSAGE_FUNC_INT( OnButtonPressed, "ButtonPressed", buttonIndex );
	// SFM: slots 260..262 (0x24f930 / 0x24f970 / 0x24f980)
	MESSAGE_FUNC_PARAMS( OnTextChanged, "TextChanged", params );
	MESSAGE_FUNC_PARAMS( OnTextKillFocus, "TextKillFocus", params );
	MESSAGE_FUNC_PARAMS( OnTextNewLine, "TextNewLine", params );

	// IGraphEditorEventListener (SFM: slots 0/1 -> 0x24ff60 = UpdateKeyEntries, slot 4 = 0x24ff70)
	virtual void Slot0_6d6c60();
	virtual void Slot1_6d6c60();
	virtual void Slot4_6d6c60();

	// SFM: one per button mode, 0x18 bytes (AddButtonMode 0x2503d0, SetButtonMode 0x24fcc0)
	struct ButtonMode_t
	{
		int							m_nMode;
		vgui::IImage				*m_pImage;
		CUtlString					m_ToolTipText;
	};

	struct ButtonEntry_t
	{	
		// SFM: still 0x40 bytes: m_pButton +0x24, current mode +0x28, modes +0x2c (0x2505a0, 0x24fcc0)
		CUtlString					m_Name;				// Name assigned to the button
		int							m_nIdentifier;		// Button identifier
		int							m_nGroup;			// Index of the button group to which the button belongs
		bool						m_bToggle;			// Flag indicating if the button is a toggle button
		FnGraphToolbarButtonPress	m_pfnCallback;		// Pointer to the function to be called when the button is pressed
		void						*m_pCallbackData;	// Pointer to be passed to callback function
		vgui::Button				*m_pButton;			// Pointer to the button ui element
		ButtonMode_t				*m_pCurrentMode;
		CUtlVector< ButtonMode_t >	m_Modes;

		// SFM: inlined into AddButtonMode 0x2503d0 (its InsertBefore 0x2502f0 stays a call)
		void AddMode( int nMode, const char *pImage, const char *pToolTipText )
		{
			int nIndex = m_Modes.AddToTail();
			ButtonMode_t &mode = m_Modes[ nIndex ];
			mode.m_nMode = nMode;
			mode.m_pImage = vgui::scheme()->GetImage( pImage, false );
			mode.m_ToolTipText = pToolTipText;
		}
	};

	// SFM: fields from the ctor 0x2507e0 / ApplySchemeSettings 0x24f9e0
	CGraphEditorPanel				*m_pGraphPanel;		// +0x250
	vgui::TextEntry					*m_pTimeEntry;		// +0x254 "TimeEntry"
	vgui::TextEntry					*m_pValueEntry;		// +0x258 "ValueEntry"
	bool							m_bTimeEdited;		// +0x25c
	bool							m_bValueEdited;		// +0x25d
	Color							m_EntryBgColor;		// +0x25e "TextEntry.BgColor"
	Color							m_MixedBgColor;		// +0x262 (72,32,32): keys differ
	CUtlVector< ButtonEntry_t >		m_ButtonSet;		// +0x268 Array of buttons in the toolbar

// DECOMP: soft
	// SFM: inline lookup shared by AddButtonMode 0x2503d0 / SetButtonMode 0x24fcc0
	int FindButtonEntry( int nButtonId ) const
	{
		int nNumButtons = m_ButtonSet.Count();
		for ( int iButton = 0; iButton < nNumButtons; ++iButton )
		{
			if ( m_ButtonSet[ iButton ].m_nIdentifier == nButtonId )
				return iButton;
		}
		return -1;
	}
	static ButtonMode_t *FindButtonMode( ButtonEntry_t *pEntry, int nMode )
	{
		int nNumModes = pEntry->m_Modes.Count();
		for ( int iMode = 0; iMode < nNumModes; ++iMode )
		{
			if ( pEntry->m_Modes[ iMode ].m_nMode == nMode )
				return &pEntry->m_Modes[ iMode ];
		}
		return NULL;
	}
// DECOMP: endsoft
};


#endif // GRAPHEDITORTOOLBAR_H
