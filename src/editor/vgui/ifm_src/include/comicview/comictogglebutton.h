// CComicToggleButton (vgui::ToggleButton, ctor 0x48850, ??_G 0x48950, vftable 0xa93f24, 315 slots, 0x268 bytes):
// an image toggle button of the comic editor toolbars. The generated declaration (comic/comic_panels.h) is
// hidden and redeclared with fields. Whole class soft.
#ifndef COMICVIEW_COMICTOGGLEBUTTON_H
#define COMICVIEW_COMICTOGGLEBUTTON_H

#include "comicview/comicview_comicpanels.h"
#include "vgui_controls/ToggleButton.h"
#include "vgui_controls/ImageList.h"

// DECOMP: soft
class CComicToggleButton : public vgui::ToggleButton
{
	DECLARE_CLASS_SIMPLE( CComicToggleButton, vgui::ToggleButton );
public:
	virtual ~CComicToggleButton();	// ??_G 0x48950
protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );	// slot 94, 0x48390
public:
	virtual void SetSelected( bool state );	// slot 277, 0x48610
	virtual void DoClick();	// slot 283, 0x48510
	virtual void SetImages( const char *pUnselected, const char *pSelected );	// slot 308, 0x48750
	virtual int Slot309_9dab40( int a1 );
	virtual int Slot310_487a0();
	virtual int Slot311_487b0( int a1 );
	virtual int Slot312_9de340();
	virtual void SetUnk264( bool b );	// slot 313, 0x487c0
	virtual void SetUnk265( bool b );	// slot 314, 0x487d0

	int CountSelectedInCluster();	// 0x48450

public:
	char m_pad243[ 0x244 - 0x243 ];
	int m_unk244;	// +0x244
	int m_unk248;	// +0x248
	vgui::ImageList m_Images;	// +0x24c
	bool m_bUnk264;	// +0x264
	bool m_bUnk265;	// +0x265
};
// DECOMP: endsoft

#endif // COMICVIEW_COMICTOGGLEBUTTON_H
