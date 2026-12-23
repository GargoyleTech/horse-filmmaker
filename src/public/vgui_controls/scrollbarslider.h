//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#ifndef SCROLLBARSLIDER_H
#define SCROLLBARSLIDER_H

#ifdef _WIN32
#pragma once
#endif

#include <vgui/vgui.h>
#include <vgui_controls/Panel.h>

namespace vgui
{

class IBorder;

//-----------------------------------------------------------------------------
// Purpose: ScrollBarSlider bar, as used in ScrollBar's
//-----------------------------------------------------------------------------
class ScrollBarSlider : public Panel
{
	DECLARE_CLASS_SIMPLE( ScrollBarSlider, Panel );

public:

	enum SliderBorderType_t
	{
		Slider_Idle = 0,
		Slider_Hover,
		Slider_Dragging,

		Slider_Count,
	};

	ScrollBarSlider(Panel *parent, const char *panelName, bool vertical);

	// Set the ScrollBarSlider value of the nob.
	virtual void SetValue(int value); 
	virtual int  GetValue();

	// Check whether the scroll bar is vertical or not
	virtual bool IsVertical();

	// Set max and min range of lines to display
    virtual void SetRange(int min, int max);	
	
	virtual void GetRange(int &min, int &max);

	// Set number of rows that can be displayed in window
	virtual void SetRangeWindow(int rangeWindow); 

	// Get number of rows that can be displayed in window
	virtual int GetRangeWindow(); 

	// Set the size of the ScrollBarSlider nob
	virtual void SetSize(int wide, int tall);

	// Get current ScrollBarSlider bounds
	virtual void GetNobPos(int &min, int &max);	

	virtual bool HasFullRange();
	virtual void SetButtonOffset(int buttonOffset);
	virtual void OnCursorMoved(int x, int y);
	virtual void OnMousePressed(MouseCode code);
	virtual void OnMouseDoublePressed(MouseCode code);
	virtual void OnMouseReleased(MouseCode code);

	// Return true if this slider is actually drawing itself
	virtual bool IsSliderVisible( void );
	virtual bool IsMouseOverNob();

protected:
	virtual void Paint();
	virtual void PaintBackground();
	virtual void PerformLayout();
	virtual void ApplySchemeSettings(IScheme *pScheme);

	virtual void OnCursorEntered();
	virtual void OnCursorExited();

private:
	virtual void RecomputeNobPosFromValue();
	virtual void RecomputeValueFromNobPos();
	virtual void SendScrollBarSliderMovedMessage();
	virtual void SendScrollBarSliderReleasedMessage();
	void SetNobFocusColor( const Color &color );
	void SetNobDragColor( const Color &color );

	bool _vertical;
	bool _dragging;
	bool m_bCursorOver;
	int _nobPos[2];
	int _nobDragStartPos[2];
	int _dragStartPos[2];
	int _range[2];
	int _value;		// the position of the ScrollBarSlider, in coordinates as specified by SetRange/SetRangeWindow
	int _rangeWindow;
	int _buttonOffset;
	int m_nNobInset;
	IBorder *_ScrollBarSliderBorder[ Slider_Count ];
	Color m_NobFocusColor;
	Color m_NobDragColor;
	// SFM: four more default-constructed (zeroed) Colors after the nob colors (stock ctor 0x10a0d470 zeroes +0x1cc..+0x1d8
	// together with the nob colors; sizeof is 0x1dc per the allocation in ScrollBar's ctor 0x109c89b0). Names unknown.
	Color m_SFMUnknownColor1CC;
	Color m_SFMUnknownColor1D0;
	Color m_SFMUnknownColor1D4;
	Color m_SFMUnknownColor1D8;
};

} // namespace vgui

#endif // SCROLLBARSLIDER_H
