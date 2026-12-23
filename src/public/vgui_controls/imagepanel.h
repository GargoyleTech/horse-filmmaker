//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef IMAGEPANEL_H
#define IMAGEPANEL_H

#ifdef _WIN32
#pragma once
#endif

#include <vgui/vgui.h>
#include <vgui_controls/Panel.h>
#include "tier1/utlstring.h" // SFM: for the color name members

namespace vgui
{

class IImage;

//-----------------------------------------------------------------------------
// Purpose: Panel that holds a single image
//-----------------------------------------------------------------------------
class ImagePanel : public Panel
{
	DECLARE_CLASS_SIMPLE( ImagePanel, Panel );
public:
	ImagePanel(Panel *parent, const char *name);
	~ImagePanel();

	virtual void SetImage(IImage *image);
	virtual void SetImage(const char *imageName);
	virtual IImage *GetImage();
	char *GetImageName();

	// sets whether or not the image should scale to fit the size of the ImagePanel (defaults to false)
	void SetShouldScaleImage( bool state );
	bool GetShouldScaleImage();
	void SetScaleAmount( float scale );
	float GetScaleAmount( void );

	// set the color to fill with, if no image is specified
	void SetFillColor( Color col );
	Color GetFillColor();

	virtual Color GetDrawColor( void );
	virtual void SetDrawColor( Color color );

	virtual void ApplySettings(KeyValues *inResourceData);

	// unhooks and evicts image if possible, caller must re-establish
	bool EvictImage();
	
	int GetNumFrames();
	void SetFrame( int nFrame );
	int GetFrame() const;

	void SetRotation( int iRotation ) { m_iRotation = iRotation; }

protected:
	virtual void PaintBackground();
	virtual void GetSettings(KeyValues *outResourceData);
	virtual const char *GetDescription();
	virtual void OnSizeChanged(int newWide, int newTall);
	virtual void ApplySchemeSettings( IScheme *pScheme );

private:
	IImage *m_pImage;
	char *m_pszImageName;
	// SFM: stock layout (ctor 0x109ccdc0, GetSettings 0x109cc590; sizeof 0x1d0 from the allocations before each ctor call):
	// color names are CUtlStrings at +0x18c/+0x19c, each settable flag is followed by a byte no ImagePanel code touches
	// (+0x1ad, +0x1b8): the register objects of their message handlers (ctor 0x109ccdc0 registers 0x109ccc80 "scaleImage"
	// DATATYPE_BOOL and 0x109ccd20 "scaleAmount" DATATYPE_FLOAT, param "paramName"; vtable slots 236/237 = 0x109ccbe0 /
	// 0x109ccbf0). The colors are packed at +0x1b9/+0x1bd, and there are no tile override members. Handler names guessed.
	CUtlString m_pszFillColorName;
	CUtlString m_pszDrawColorName;
	bool m_bScaleImage;
	MESSAGE_FUNC_BOOL( OnSetScaleImage, "scaleImage", paramName ) { m_bScaleImage = paramName; }
	bool m_bTileImage;
	bool m_bTileHorizontally;
	bool m_bTileVertically;
	float m_fScaleAmount;
	MESSAGE_FUNC_FLOAT( OnSetScaleAmount, "scaleAmount", paramName ) { m_fScaleAmount = paramName; }
	Color m_FillColor;
	Color m_DrawColor;
	int m_iRotation;
	bool m_bFrameImage;
	int m_iFrame;
};

} // namespace vgui

#endif // IMAGEPANEL_H
