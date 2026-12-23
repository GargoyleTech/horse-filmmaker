//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Creates a Message box with a question in it and yes/no buttons
//
// $NoKeywords: $
//=============================================================================//

#ifndef TOOLTIP_H
#define TOOLTIP_H

#ifdef _WIN32
#pragma once
#endif

#include <vgui/vgui.h>
#include <vgui_controls/Controls.h>
#include <utlvector.h>

namespace vgui
{

//-----------------------------------------------------------------------------
// Purpose: Tooltip for a panel - shows text when cursor hovers over a panel
//-----------------------------------------------------------------------------
class BaseTooltip
{
public:
	BaseTooltip(Panel *parent, const char *text = NULL);
	// SFM: virtual destructor in slot 0 (stock BaseTooltip vtable 0x10df43e0 slot 0 = 0x109f1970, the deleting destructor that
	// destroys m_Text at +4); every other slot moves up by one (Panel::GetSettings 0x1099d1c0 calls GetText via slot 2)
	virtual ~BaseTooltip() {}

	virtual void SetText(const char *text);
	virtual const char *GetText();

	virtual void ShowTooltip(Panel *currentPanel);
	virtual void HideTooltip();

	bool		 ShouldLayout( void );
	virtual void PerformLayout() { return; }
	virtual void PositionWindow( Panel *pTipPanel );
	// SFM: three empty virtuals after PositionWindow (stock slots 7/8/9 = 0x101f3e50 "ret 4", 0x101f3e50, 0x105f2410 "ret 8";
	// TextTooltip overrides slot 7 with 0x109f1580). Real names and argument types unknown.
	virtual void SFM_Unknown_TooltipSlot7( int a ) {}
	virtual void SFM_Unknown_TooltipSlot8( int a ) {}
	virtual void SFM_Unknown_TooltipSlot9( int a, int b ) {}

	void ResetDelay();
	void SetTooltipFormatToSingleLine();
	void SetTooltipFormatToMultiLine();
	void SetTooltipDelay(int tooltipDelayMilliseconds);
	int GetTooltipDelay();
	void SetEnabled( bool bState );

protected:
	// SFM: m_Text is the first member (+4) in stock (deleting dtor 0x109f1970, GetText slot 2 returns [this+4]; flags at +0x20).
	// The donor's m_pParent is kept after the flags (+0x24, where the stock TextTooltip keeps a Panel pointer).
	CUtlVector<char> m_Text;
	int _delay;			// delay that counts down
	int _tooltipDelay;	// delay before tooltip comes up.
	bool _makeVisible : 1;
	bool _displayOnOneLine : 1;
	bool _isDirty : 1;
	bool _enabled : 1;
	Panel *m_pParent;
};

class TextTooltip : public BaseTooltip
{
public:
	TextTooltip(Panel *parent, const char *text = NULL);
	~TextTooltip();

	virtual void SetText(const char *text);
	virtual void ShowTooltip(Panel *currentPanel);
	virtual void HideTooltip();
	virtual void SizeTextWindow();
	virtual void PerformLayout();
};

};

#endif // TOOLTIP_H
