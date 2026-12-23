// CComicPageTransportPage (EditablePanel, ctor 0x42710, ??_G 0x40d60, 290 slots, 0x290 bytes) and its page strip
// CComicPageTransportView (CMouseDraggablePanel, ??_G 0x44d70?, 244 slots, 0x278 bytes). The generated
// declarations (comic/comic_panels.h, panels/panels_panels.h) are hidden and redeclared with fields.
// Whole classes soft (slot names are guesses; message names from the message map where known).
#ifndef COMICVIEW_COMICTRANSPORT_H
#define COMICVIEW_COMICTRANSPORT_H

#include "comicview/comicview_panels.h"
#include "comicview/comicview_comicpanels.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/PHandle.h"
#include "comicview/comicview_types.h"

// DECOMP: soft
// a page thumbnail of the strip (CComicPageTransportPageImage; CMouseDraggablePanel has 234 slots)
class CSoftTransportPageImage : public CMouseDraggablePanel
{
public:
	virtual void Paint();	// slot 137
	virtual void SoftPad234();
	virtual void SoftPad235();
	virtual void SoftPad236();
	virtual void SoftPad237();
	virtual void SoftPad238();
	virtual void SoftPad239();
	virtual void SoftPad240();
	virtual void SoftPad241();
	virtual void SoftPad242();
	virtual void SoftPad243();
	virtual void SoftPad244();
	virtual CDmeComicPage *Unk245();	// slot 245
	virtual void Unk246( int a, float flScale );	// slot 246
};

class CComicPageTransportView : public CMouseDraggablePanel
{
	DECLARE_CLASS_SIMPLE( CComicPageTransportView, CMouseDraggablePanel );
public:
	virtual ~CComicPageTransportView();
	virtual void Repaint();	// slot 4, 0x44b20
	virtual void OnSizeChanged( int wide, int tall );	// slot 11, 0x43db0
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );	// slot 94, 0x43d20
	virtual void OnMousePressed( vgui::MouseCode code );	// slot 114, 0x43e60
	virtual void PerformLayout();	// slot 143, 0x45010

	virtual void SetOrientation( int nOrientation );	// slot 234, 0x43d60
	virtual int GetOrientation();	// slot 235, 0x43d80
	virtual void SetUnk26c( int n, bool bLayout );	// slot 236, 0x43d90
	virtual int GetFirstVisiblePage();	// slot 237 (folded 0xd64c0)
	virtual int GetFirstHiddenImage();	// slot 238, 0x44660
	virtual void RepaintPage( CDmeComicPage *pPage );	// slot 239, 0x44b60
	virtual void Slot240();	// slot 240, 0x446e0
	virtual void Slot241();	// slot 241, 0x44740
	virtual void Slot242( CUtlVector< KeyValues * > &data, float x, float y );	// slot 242, 0x453c0 (paste/drop data)
	virtual void DropPage( CDmeComicPage *pPage, float x, float y );	// slot 243, 0x44be0

public:
	char m_pad1cf[ 0x1d4 - 0x1cf ];
	vgui::HFont m_hFont;	// +0x1d4 "DmePropertyVeryLarge"
	char m_pad1d8[ 0x258 - 0x1d8 ];
	CUtlVector< CSoftTransportPageImage * > m_Images;	// +0x258
	int m_nUnk26c;	// +0x26c
	int m_nOrientation;	// +0x270 (0 horizontal, 1 vertical)
	float m_flZoom;	// +0x274
};

class CComicPageTransportPage : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CComicPageTransportPage, vgui::EditablePanel );
protected:
	virtual void OnSizeChanged( int wide, int tall );	// slot 11, 0x40de0
public:
	virtual ~CComicPageTransportPage();	// ??_G 0x40d60
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void OnDelete();	// slot 107, 0x40860 ("Delete")
	virtual void Slot258_40d90();
	virtual void Slot259_40680();
	virtual void Slot260_40770( CDmeComicPage *pPage );
	virtual void Slot261_40790( bool bLayout );
	virtual bool Slot262_97c360();
	virtual void Slot263_40e10();
	virtual void Slot264_40520( KeyValues *pParams );	// "ScrollBarSliderMoved"
	virtual void Slot265_41430( KeyValues *pParams );	// page number entered
	virtual void Slot266_40ef0( int a1 );
	virtual void Slot267_2eaa0();
	virtual void Slot268_407d0();	// "Create15Pages"
	virtual void Slot269_407f0();	// "CreateNewPage"
	virtual void Slot270_40810( int a1, int a2 );	// "AddPageWithDimension"
	virtual void Slot271_413a0();
	virtual void Slot272_41520( int a1 );	// "SetLayout"
	virtual void Slot273_40830();	// "Cut"
	virtual void Slot274_42f20();	// "Copy"
	virtual void Slot275_41640();	// "Paste"
	virtual void Slot276_6d6c60();
	virtual void Slot277_40880();
	virtual void Slot278_40890();	// "GoLastPage"
	virtual void Slot279_408a0();	// "GoPreviousPage"
	virtual void Slot280_408b0();	// "GoNextPage"
	virtual void Slot281_408c0();	// "GoSelectedPage"
	virtual void Slot282_408d0();
	virtual void Slot283_40990();
	virtual void Slot284_40a40();
	virtual void Slot285_40b40( KeyValues *pParams );	// "AddPageWithSize"?
	virtual void Slot286_40c30();	// "CursorLeft"
	virtual void Slot287_40c60();	// "CursorRight"
	virtual void Slot288_40c90();	// "CursorUp"
	virtual void Slot289_40cc0();	// "CursorDown"

	void Unk_405b0();	// stock 0x405b0

public:
	vgui::ScrollBar *GetScrollBar();	// stock 0x404f0 (orientation 0: +0x28c, 1: +0x288)

	char m_pad247[ 0x278 - 0x247 ];
	vgui::PHandle m_hCustomPageDialog;	// +0x278
	CComicPageTransportView *m_pView;	// +0x27c
	vgui::Label *m_pPagesLabel;	// +0x280 ("/ %d")
	vgui::TextEntry *m_pPageEntry;	// +0x284 (page number entry)
	vgui::ScrollBar *m_pUnk288;	// +0x288 (vertical)
	vgui::ScrollBar *m_pUnk28c;	// +0x28c (horizontal)
};
// CComicCustomPageDialog (ctor 0x402d0, 0x2ec bytes)
class CSoftComicCustomPageDialog : public vgui::Panel
{
public:
	CSoftComicCustomPageDialog( vgui::Panel *pParent, const char *pTitle, bool b );
	void Unk_40040( int nWidth, int nHeight );	// stock 0x40040
	char m_pad180[ 0x2ec - sizeof( vgui::Panel ) ];
};
// the comic settings the manager returns from 0x2ac0 (page width +0x60, height +0x68)
struct CSoftComicPageSettings
{
	char m_pad0[ 0x60 ];
	int m_nWidth;	// +0x60
	int m_pad64;
	int m_nHeight;	// +0x68
};
// CDmeComicPage slot 15: page number
class CSoftComicPageNumber : public CSoftVPad_15
{
public:
	virtual int Unk15();
};
// DECOMP: endsoft

#endif // COMICVIEW_COMICTRANSPORT_H
