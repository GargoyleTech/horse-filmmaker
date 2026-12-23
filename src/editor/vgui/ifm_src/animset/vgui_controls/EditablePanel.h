//========= Copyright � 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef EDITABLEPANEL_H
#define EDITABLEPANEL_H

#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Panel.h>
#include <vgui_controls/FocusNavGroup.h>
#include "tier1/utlmap.h" // SFM: for the new EditablePanel members
#include "tier1/utldict.h"
#include "tier1/utlvector.h"
#include "tier1/utlrbtree.h"

namespace vgui
{

//-----------------------------------------------------------------------------
// Purpose: Panel that supports editing via the build dialog
//-----------------------------------------------------------------------------
class EditablePanel : public Panel
{
	DECLARE_CLASS_SIMPLE( EditablePanel, Panel );

public:
	EditablePanel(Panel *parent, const char *panelName);
	EditablePanel(Panel *parent, const char *panelName, HScheme hScheme);

	virtual ~EditablePanel();

	// Load the control settings - should be done after all the children are added
	// If you pass in pPreloadedKeyValues, it won't actually load the file. That way, you can cache
	// the keyvalues outside of here if you want to prevent file accesses in the middle of the game.
	virtual void LoadControlSettings(const char *dialogResourceName, const char *pathID = NULL, KeyValues *pPreloadedKeyValues = NULL, KeyValues *pConditions = NULL);
	virtual void ApplySettings(KeyValues *inResourceData);

	virtual void PerformLayout();

	// sets the name of this dialog so it can be saved in the user config area
	// use dialogID to differentiate multiple instances of the same dialog
	virtual void LoadUserConfig(const char *configName, int dialogID = 0);
	virtual void SaveUserConfig();

	// combines both of the above, LoadControlSettings & LoadUserConfig
	virtual void LoadControlSettingsAndUserConfig(const char *dialogResourceName, int dialogID = 0);

	// Override to change how build mode is activated
	virtual void ActivateBuildMode();

	// Return the buildgroup that this panel is part of.
	virtual BuildGroup *GetBuildGroup();

	// Virtual factory for control creation
	// controlName is a string which is the same as the class name
	virtual Panel *CreateControlByName(const char *controlName);

	// Shortcut function to set data in child controls
	virtual void SetControlString(const char *controlName, const char *string);
	// Shortcut function to set data in child controls
	virtual void SetControlString(const char *controlName, const wchar_t *string);
	// Shortcut function to set data in child controls
	virtual void SetControlInt(const char *controlName, int state);
	// Shortcut function to get data in child controls
	virtual int GetControlInt(const char *controlName, int defaultState);
	// Shortcut function to get data in child controls
	// Returns a maximum of 511 characters in the string
	virtual const char *GetControlString(const char *controlName, const char *defaultString = "");
	// as above, but copies the result into the specified buffer instead of a static buffer
	virtual void GetControlString(const char *controlName, char *buf, int bufSize, const char *defaultString = "");
	// sets the enabled state of a control
	virtual void SetControlEnabled(const char *controlName, bool enabled);
	virtual void SetControlVisible(const char *controlName, bool visible);

	// localization variables (used in constructing UI strings)
	// after the variable is set, causes all the necessary sub-panels to update
	virtual void SetDialogVariable(const char *varName, const char *value);
	virtual void SetDialogVariable(const char *varName, const wchar_t *value);
	virtual void SetDialogVariable(const char *varName, int value);
	virtual void SetDialogVariable(const char *varName, float value);

	// Focus handling
	// Delegate focus to a sub panel
	virtual void RequestFocus(int direction = 0);
	virtual bool RequestFocusNext(VPANEL panel);
	virtual bool RequestFocusPrev(VPANEL panel);
	// Pass the focus down onto the last used panel
	virtual void OnSetFocus();
	// Update focus info for navigation
	virtual void OnRequestFocus(VPANEL subFocus, VPANEL defaultPanel);
	// Get the panel that currently has keyfocus
	virtual VPANEL GetCurrentKeyFocus();
	// Get the panel with the specified hotkey
	virtual Panel *HasHotkey(wchar_t key);

	virtual void OnKeyCodeTyped( KeyCode code );

	// Handle information requests
	virtual bool RequestInfo(KeyValues *data);
	/* INFO HANDLING
		"BuildDialog"
			input:
				"BuildGroupPtr" - pointer to the panel/dialog to edit
			returns:
				"PanelPtr" - pointer to a new BuildModeDialog()

		"ControlFactory"
			input:
				"ControlName" - class name of the control to create
			returns:
				"PanelPtr" - pointer to the newly created panel, or NULL if no such class exists
	*/	
	// registers a file in the list of control settings, so the vgui dialog can choose between them to edit
	virtual void RegisterControlSettingsFile(const char *dialogResourceName, const char *pathID = NULL);
	// SFM: message handler registered as "ScrollBarSliderMoved" ahead of "DefaultButtonSet" (stock evidence: EditablePanel ctor
	// 0x109b88f0 calls 0x109b6af0 first); its vtable slot 251 = 0x109d0d50 is "this->InvalidateLayout(false, false)".
	// Function name guessed; inline body reproduces the stock code.
	// SFM: renamed from OnScrollBarSliderMoved: CheckButtonList's own OnScrollBarSliderMoved does not override this slot in stock
	// (CheckButtonList vtable 0x10df5f84 keeps slot 251 = 0x109d0d50 and adds slot 259 = 0x109d8130 for its handler).
	MESSAGE_FUNC( OnScrollBarSliderMovedInternal, "ScrollBarSliderMoved" ) { InvalidateLayout(); }

	// localization variables - only use this if you need to iterate the variables, use the SetLoc*() to set them
	KeyValues *GetDialogVariables();

protected:
	virtual void PaintBackground();

	// nav group access
	virtual FocusNavGroup &GetFocusNavGroup();

	// called when default button has been set
	MESSAGE_FUNC_HANDLE( OnDefaultButtonSet, "DefaultButtonSet", button );
	// called when the current default button has been set
	MESSAGE_FUNC_HANDLE( OnCurrentDefaultButtonSet, "CurrentDefaultButtonSet", button );
    MESSAGE_FUNC( OnFindDefaultButton, "FindDefaultButton" );
	// SFM: new one-arg virtual after OnFindDefaultButton that sets the bool member at +0x224 to true
	// (stock evidence: EditablePanel vtable 0x10de34ac slot 256 = 0x109b37b0 "mov byte [ecx+0x224],1; ret 4"). Real name unknown.
	virtual void SFM_Unknown_EditablePanelSlot256(int a) { m_bSFMUnknown224 = true; }
	// SFM: (animset lane shadow, same as the document/tools3d lanes) SFM's EditablePanel overrides four more Panel
	// virtuals: stock EditablePanel vftable 0x10de34ac slot 23 = 0x9b57b0, slot 117 = 0x9b7070, slot 142 = 0x9b6f70,
	// slot 210 = 0x9b94a0 (vgui::Panel vftable has 0x9969e0 / 0x995420 / 0x6d6c60 / 0x999370). Names are the overridden ones.
	// DECOMP: soft
	virtual int SFM_Unknown_ClientSlot23();
	virtual void OnMouseWheeled(int delta);
	virtual void PostChildPaint();
	virtual void OnLayoutFileChanged(const char *file);
	// DECOMP: endsoft

	// overrides
	virtual void OnChildAdded(VPANEL child);
	virtual void OnSizeChanged(int wide, int tall);
	virtual void OnClose();

	// user configuration settings
	// this is used for any control details the user wants saved between sessions
	// eg. dialog positions, last directory opened, list column width
	virtual void ApplyUserConfigSettings(KeyValues *userConfig);

	// returns user config settings for this control
	virtual void GetUserConfigSettings(KeyValues *userConfig);

	// optimization for text rendering, returns true if text should be rendered immediately after Paint()
	// disabled for now
	// virtual bool ShouldFlushText();

private:
	void ForceSubPanelsToUpdateWithNewDialogVariables();

	BuildGroup *_buildGroup;
	FocusNavGroup m_NavGroup;
	KeyValues *m_pDialogVariables;

	// the wide and tall to which all controls are locked - used for autolayout deltas
	char *m_pszConfigName;
	int m_iConfigID;

	// SFM: 0x94 bytes of new members; stock EditablePanel is 0x244 bytes vs 0x1b0 for the donor (stock evidence: ctor 0x109b88f0;
	// derived-class members such as Frame/PropertySheet/Splitter sit 0x94 later than in the donor). Types inferred from the
	// ctor stores, names unknown:
	//   +0x1b0 RB tree with int index (lessfunc, memory, root=-1, count, firstfree=-1, lastalloc=-1, pElements); the ctor installs
	//          caseless string less 0x1006b890 when none is set
	// SFM: +0x1b0 is a CUtlDict (default caseless ctor; dtor 0x109b8ba0 calls CUtlDict::Purge 0x109b6f20, which frees each key,
	// then ~CUtlRBTree 0x109b6ec0). Elements are 40 bytes (node stride 0x3c) and start with a rect that 0x109b6f70 outlines
	// with DrawOutlinedRect (stock 0x9b8ba0)
	struct SFMUnknownDictEntry_t
	{
		int x0, y0, x1, y1;
		int m_nSFMUnknown[6];
	};
	CUtlDict< SFMUnknownDictEntry_t, int > m_SFMUnknownDict1B0;
	// SFM: +0x1d4 and +0x1e8 are CUtlVectors: the dtor calls ~CUtlVector 0x105e9db0 (RemoveAll 0x101e58d0 destroys 24-byte
	// elements holding a CUtlVector at +4) and the int/pointer ~CUtlVector 0x10a38ec0 (stock 0x9b8ba0)
	struct SFMUnknownVecEntry_t
	{
		int m_nSFMUnknown;
		CUtlVector< int > m_SFMUnknownList;
	};
	CUtlVector< SFMUnknownVecEntry_t > m_SFMUnknownVec1D4;
	// SFM: +0x1e8..+0x203 is one object (vector, dword, bool): the ctor 0x109b88f0 schedules its CUtlString lea ahead of all
	// seven stores, which only happens when they come from one inlined constructor (stock 0x9b88f0)
	struct SFMUnknownState1E8_t
	{
		SFMUnknownState1E8_t() : m_nSFMUnknown( 0 ), m_bSFMUnknown( false ) {}
		CUtlVector< int > m_SFMUnknownList;
		int m_nSFMUnknown;
		bool m_bSFMUnknown;
	};
	SFMUnknownState1E8_t m_SFMUnknown1E8;
	//   +0x204, +0x214 CUtlString (ctor calls CUtlString::CUtlString 0x1097a940 on both)
	CUtlString m_SFMUnknownString204;
	CUtlString m_SFMUnknownString214;
	//   +0x224 bool set by vtable slot 256 0x109b37b0
	bool m_bSFMUnknown224;
	//   +0x228 RB tree with 16-bit index (lessfunc=0, memory, root=-1, count=0, firstfree=-1, lastalloc=-1, pElements)
	// SFM: index type is signed short: the ctor stores root/firstfree/lastalloc from the same register as the int -1 of the
	// dict above, which the compiler only shares for (short)-1, never for (unsigned short)0xffff; the less func is
	// SetDefLessFunc'd at the end of the ctor (stock 0x9b88f0)
	CUtlRBTree< int, short > m_SFMUnknownTree228;
};

} // namespace vgui

#endif // EDITABLEPANEL_H
